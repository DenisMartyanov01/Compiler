#pragma once

#include <string>
#include <regex>
#include <fstream>
#include <sstream>
#include <vector>
#include <stack>
#include <iostream>

enum TokenType {
	KEYWORD, IDENTIFIER, OPERATOR, DELIMITER, INTEGER, FLOAT_POINT, STRING, BOOL
};

class LexAnalyzer
{
public:

	static bool is_int(const std::string& word )
	{
		try {
			size_t pos;
			std::stoi(word, &pos);
			return pos == word.length(); 
		} catch (const std::invalid_argument&) {
			return false;
		} catch (const std::out_of_range&) {
			return false;
		}
	
	}

	static bool is_float(const std::string& word )
	{
		try {
			size_t pos;
			std::stof(word, &pos);
			return pos == word.length(); 
		} catch (const std::invalid_argument&) {
			return false;
		} catch (const std::out_of_range&) {
			return false;
		}
	
	}

	static std::vector<std::pair<std::string, TokenType>> SplitCode(const std::string& code)
	{
		const std::string DELIMITERS = ",; \n(){}";
		const std::vector<std::string> KEYWORDS = {"int", "return", "const", "char", "float", "for", "if", "else"};
		const std::vector<std::string> OPERATORS = { "*", "=", "<", "+", "-", "/", "<=", ">=", "+=", "-=", "<<", "==", "++", "%" };

		std::vector<std::pair<std::string, TokenType>> result;

		std::string word = "";

		bool is_string = false;


		auto addWord = [&word, &result, DELIMITERS, KEYWORDS, OPERATORS]() 
		{
			if (word.empty()) return;

			TokenType type;

			type = IDENTIFIER;

			if (word.length() == 1)
			{
				for (char c : DELIMITERS)
				{
					if (std::string(1, c) == word)
					{
						type = DELIMITER;
						break;
					}
				}
			}

			if (is_int(word))
			{
				type = INTEGER;
			}
			
			else if (is_float(word))
			{
				type = FLOAT_POINT;
			}

			else if (is_int({word[0]}))
			{
				throw std::runtime_error( "IDENTIFIER can't start from number" );
			}

			else if (word.find("\"") != -1 || (word.find("\'") != -1))
			{
				type = STRING;
			}

			else if ( word == "false" || word == "true" )
			{
				type = BOOL;
			}

			else 
			{
				for (const std::string& s : KEYWORDS)
				{
					if (s == word)
					{
						type = KEYWORD;
						break;
					}
				}

				for (const std::string& s : OPERATORS)
				{
					if (s == word)
					{
						type = OPERATOR;
						break;
					}
				}

			}


			result.push_back({ word, type });
			word.clear(); 

		};

		bool flag = false;

		for (char c : code)
		{
			if (c == '\"')
			{
				if (is_string) 
				{
					is_string = false;
					word += c;
					addWord();
					continue;
				}
				is_string = true;

			}

			for (char d : DELIMITERS)
			{
				if (d == c)
				{
					addWord();

					if (c != ' ' && c != '\n')
					{
						word = c;

						addWord();
					}

					flag = true;
					break;
				}
			}

			if (flag)
			{
				flag = false;
				continue;
			}

			word += c;

		}

		addWord();

		return result;
	}

};