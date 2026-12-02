#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
/*
 * TinyJS
 *
 * A single-file Javascript-alike engine
 *
 * Authored By Gordon Williams <gw@pur3.co.uk>
 *
 * Copyright (C) 2009 Pur3 Ltd
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 * of the Software, and to permit persons to whom the Software is furnished to do
 * so, subject to the following conditions:

 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.

 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

 /*
  * This is a program to run all the tests in the tests folder...
  */

#include "TinyJS.h"
#include "TinyJS_Functions.h"
#include "TinyJS_MathFunctions.h"
#include <assert.h>
#include <sys/stat.h>
#include <string>
#include <sstream>
#include <stdio.h>
#include <vector>
#include "ltn_String.h"
bool
run_test(const char* filename)
{
	printf("TEST %s ", filename);
	struct stat results;
    if (stat(filename, &results) != 0) {
		printf("Cannot stat file! '%s'\n", filename);
		return false;
	}
	int size = results.st_size;
	FILE* file = fopen(filename, "rb");

	/* if we open as text, the number of bytes read may be > the size we read */
    if( !file ) {
		printf("Unable to open file! '%s'\n", filename);
		return false;
	}
	char* buffer = new char[size + 1];
	auto actualRead = fread(buffer, 1, size, file);
	buffer[actualRead] = 0;
	buffer[size] = 0;
	fclose(file);
	CTinyJS s;
	registerFunctions(&s);
	registerMathFunctions(&s);
	s.root->addChild("result", new CScriptVar("0", SCRIPTVAR_FLAGS::SCRIPTVAR_INTEGER));
	try {
		s.execute(buffer);
	}catch (CScriptException* e){
		printf("ERROR: %s\n", e->text.c_str());
	}
	bool pass = s.root->getParameter("result")->getBool();
	if (pass) {
		printf("PASS\n");
	}else{
		char fn[64];
		sprintf(fn, "%s.fail.js", filename);
		FILE* f = fopen(fn, "wt");
		if (f){
			wString symbols;
			s.root->getJSON(symbols);
			fprintf(f, "%s", symbols.c_str());
			fclose(f);
		}
		printf("FAIL - symbols written to %s\n", fn);
	}
	delete[] buffer;
	return pass;
}

void js_print2(CScriptVar* v, void* userdata) {
	printf("> %s\n", v->getParameter("text")->getString().c_str());
}

void js_dump(CScriptVar* v, void* userdata) {
	CTinyJS* js = (CTinyJS*)userdata;
	js->root->trace(">  ");
}

bool run_string_tests()
{
	wString formatted;
	formatted.sprintf("%llu", 18446744073709551615ULL);
	if (formatted != "18446744073709551615") {
		printf("STRING TEST unsigned long long formatting FAIL: %s\n", formatted.c_str());
		return false;
	}
	printf("STRING TEST unsigned long long formatting PASS\n");
	return true;
}

void run_command_line_mode()
{
	printf("\nEntering command-line mode. Type 'exit' to quit.\n");
	CTinyJS s;
	registerFunctions(&s);
	registerMathFunctions(&s);

	char line[2048];
	while (true) {
		printf("js> ");
		if (!fgets(line, sizeof(line), stdin)) {
			printf("\n");
			break;
		}

		std::string input(line);
		while (!input.empty() && (input.back() == '\n' || input.back() == '\r')) {
			input.pop_back();
		}
		if (input.empty()) {
			continue;
		}
		if (input == "exit" || input == "quit") {
			break;
		}

		try {
			s.execute(input.c_str());
		}
		catch (CScriptException* e) {
			printf("ERROR: %s\n", e->text.c_str());
		}
	}
}

int main(int argc, char** argv)
{
	printf("TinyJS test runner\n");
	printf("USAGE:\n");
	printf("   ./run_tests test.js       : run just one test\n");
	printf("   ./run_tests               : run all tests\n");

	int exitCode = 0;
	if (argc == 2)
	{
		exitCode = !run_test(argv[1]);
		run_command_line_mode();
		return exitCode;
	}
	if (!run_string_tests()) {
		exitCode = 1;
		run_command_line_mode();
		return exitCode;
	}

	const char* test_patterns[] = {
		"tests/test%03d.js",
		"../tests/test%03d.js",
		"../../tests/test%03d.js",
		"../../../tests/test%03d.js"
	};
	int test_num = 1;
	int count = 0;
	int passed = 0;
	while (test_num < 1000)
	{
		char fn[64];
		bool found = false;
		for (const auto& pattern : test_patterns) {
			sprintf(fn, pattern, test_num);
			if (wString::file_exists(fn)) {
				found = true;
				break;
			}
		}

		// if no matching file exists in any known relative location, we're done
		if (!found) {
			break;
		}

		FILE* f = fopen(fn, "r");
		if (!f) break;
		fclose(f);
		if (run_test(fn)) {
			passed++;
		}
		count++;
		test_num++;
	}
	printf("Done. %d tests, %d pass, %d fail\n", count, passed,	count - passed);
	exitCode = (count > 0 && count == passed) ? 0 : 1;
	run_command_line_mode();
	return exitCode;
}
