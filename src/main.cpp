#include <iostream>
#include <argparse.hpp>
#include <cpr/cpr.h>
#include <json.hpp>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <format>

using nlohmann::json;
namespace fs = std::filesystem;

struct ErrorAPI : public std::runtime_error {
	using std::runtime_error::runtime_error;
};

struct FileNotFound : public std::runtime_error {
	using std::runtime_error::runtime_error;
};

void upper(std::string& string) {
	for (char& character : string) {
		character = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
	}
}

std::string binary_dir() {
	std::wstring buffer(MAX_PATH, L'\0');
	while (true) {
		DWORD len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
		
		if (len == 0) {
			return "";
		}

		if (len < buffer.size()) {
			buffer.resize(len);
			return std::filesystem::path(buffer).parent_path().string();
		}

		buffer.resize(buffer.size() * 2);
	}
}

std::string fetch_api(std::string base) {
	cpr::Response response = cpr::Get(
		cpr::Url{"https://api.frankfurter.dev/v2/rates"},
		cpr::Parameters{{"base", base}}
	);

	if (response.status_code != 200) {
		throw ErrorAPI("error:" + std::format("API returned with status code {}", response.status_code));
	}

	return response.text;
}

std::string read_file(std::string path) {
	std::ifstream file(path);

	if (!file.is_open()) {
		throw FileNotFound(std::format("Could not open file at {}", path));
	}

	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}

void write_file(std::string path, std::string data) {
	std::ofstream file(path);

	if (!file.is_open()) {
		throw FileNotFound(std::format("Could not open file at {}", path));
	}

	file << data;
}

double get_rate(std::string base, std::string quote, bool verbose ) {
	std::string json_string;
	std::string cached_file_path = std::format("/data/convert/{}.json", base);
	bool file_is_cached = true;

	try {
		if (verbose) {
			std::cout << "attempting to read " << cached_file_path << std::endl;
		}
	
		json_string = read_file(binary_dir() + cached_file_path);
	} catch (const FileNotFound& error) {
		if (verbose) {
			std::cout << "could not read file" << std::endl;
		}
		
		file_is_cached = false;
		json_string = fetch_api(base);
	}

	json data = json::parse(json_string);

	if (!file_is_cached) {
		write_file(binary_dir() + std::format("\\data\\convert\\{}.json", base), data.dump(4));
	}
	
	for (const auto& item: data) {
		std::string quote_key = item["quote"];

		if (quote == quote_key) {
			return item["rate"];
		}
	}

	throw std::runtime_error("error: could not find data.");
}

int main(int argc, char* argv[]) {
	fs::path cache = binary_dir() + "\\data\\convert";

	try {
		if (!fs::is_directory(cache)){
			if (!fs::create_directories(cache)) {
				std::cerr << "error: could not create cache directory. please ensure binary is installed in a directory with write permissions, or run via admin";
				return 1;
			}
		}
	} catch (std::exception& err) {
		std::cerr << err.what();
		return 1;
	}



	argparse::ArgumentParser program("convert");

	program.add_argument("amount")
		.help("amount of the currency you would like to convert to")
		.required()
		.scan<'g', double>();

	program.add_argument("base")
		.help("the currency code (ISO standard) of the amount specified")
		.required();

	program.add_argument("quote")
		.help("the currency code (ISO standard) that you would like to convert to")
		.required();

	program.add_argument("--verbose")
		.help("output internal steps and conditions")
		.flag();

	try {
		program.parse_args(argc, argv);
	} catch (std::exception& err) {
		std::cerr << err.what() << std::endl;
		std::cerr << program;
		return 1;
	}

	
	double amount = program.get<double>("amount");
	std::string base = program.get("base");
	std::string quote = program.get("quote");
	bool verbose = program.get<bool>("--verbose");
	double rate;

	upper(base);
	upper(quote);

	try {
		rate = get_rate(base, quote, verbose);
	} catch (ErrorAPI& err) {
		std::cerr << err.what();
		return 1;
	} catch (std::exception& err){
		std::cerr << err.what();
		return 1;
	}
	

	std::cout << std::format("{}: {} --> {}({}): {}", base, amount, quote, rate, amount*rate);

	return 0;
}
