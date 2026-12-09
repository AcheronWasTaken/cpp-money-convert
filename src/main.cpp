#include <iostream>
#include <argparse.hpp>
#include <cpr/cpr.h>
#include <json.hpp>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <format>

using nlohmann::json;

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
		throw ErrorAPI(std::format("API returned with status code {}", response.status_code));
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

double get_rate(std::string base, std::string quote) {
	std::string json_string;

	try {
		json_string = read_file(binary_dir() + std::format("/data/convert/{}.json", base));
	} catch (const FileNotFound& error) {
		json_string = fetch_api(base);
	}

	json data = json::parse(json_string);
	
	for (const auto& item: data) {
		std::string quote_key = item["quote"];

		if (quote == quote_key) {
			return item["rate"];
		}
	}

	throw std::runtime_error("Could not find data.");
}


int main(int argc, char* argv[]) {
	argparse::ArgumentParser program("convert");

	program.add_argument("amount")
		.help("amount of the currency you'd like to convert")
		.required()
		.scan<'g', double>();

	program.add_argument("base")
		.help("the currency code (ISO standard) of the amount specified")
		.required();

	program.add_argument("quote")
		.help("the currency code (ISO standard) that you would like to convert to")
		.required();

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

	upper(base);
	upper(quote);

	try {
		std::cout << get_rate(base, quote);
	} catch (std::exception& err) {
		std::cerr << err.what();
	}
	

	return 0;
}
