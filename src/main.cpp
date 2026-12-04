#include <iostream>
#include <argparse.hpp>
#include <cpr/cpr.h>

double convert(double amount, std::string base, std::string quote) {
	return 1.11;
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
}
