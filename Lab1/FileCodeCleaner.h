#pragma once

#include <string>
#include <regex>
#include <fstream>
#include <sstream>
#include <stack>

class FileCodeCleaner 
{
public:
    static std::string readFile(const std::string& filename) 
    {
        std::ifstream file(filename);
        if (!file.is_open()) 
        {
            throw std::runtime_error("Can't open file: " + filename);
        }
        
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }
    
    static void writeFile(const std::string& filename, const std::string& content) 
    {
        std::ofstream file(filename);

        if (!file.is_open()) 
        {
            throw std::runtime_error("Can't create file: " + filename);
        }

        file << content;
    }
    
    static bool checkForbiddenChars(const std::string& code) 
    {
        std::regex forbiddenChars(R"([\x00-\x08\x0B\x0C\x0E-\x1F\x7F])");
        
        if (std::regex_search(code.cbegin(), code.cend(), forbiddenChars)) 
        {
            throw std::runtime_error("Forbidden characters");
        }
        
        return true;
    }

    static void checkUnclosedComments(const std::string& code) 
    {
        std::stack<char> commentStack;
        bool inString = false;
        bool inChar = false;
        bool inLineComment = false;
        
        for (size_t i = 0; i < code.length(); i++) 
        {
            char c = code[i];
            char nextChar = (i + 1 < code.length()) ? code[i + 1] : '\0';
            
            if (!inLineComment && !inString && !inChar && c == '"') 
            {
                inString = true;
                continue;
            }
            
            if (inString) 
            {
                if (c == '"' && (i == 0 || code[i-1] != '\\')) 
                {
                    inString = false;
                }
                continue;
            }

            
            if (!inLineComment && !inString && !inChar && c == '\'')
            {
                inChar = true;
                continue;
            }
            
            if (inChar) 
            {
                if (c == '\'' && (i == 0 || code[i-1] != '\\'))
                {
                    inChar = false;
                }
                continue;
            }
            

            if (!inLineComment && !inString && !inChar && c == '/' && nextChar == '/') 
            {
                inLineComment = true;
                i++; 
                continue;
            }
            
            if (inLineComment && c == '\n') 
            {
                inLineComment = false;
                continue;
            }
            

            if (!inLineComment && !inString && !inChar && c == '/' && nextChar == '*')
            {
                commentStack.push('{');
                i++; 
                continue;
            }
            
            if (!inLineComment && !inString && !inChar && c == '*' && nextChar == '/') 
            {
                if (commentStack.empty()) {
                    throw std::runtime_error( "Closing comment '*/' without opening comment '/*'" );
                } else {
                    commentStack.pop();
                    i++; 
                    continue;
                }
            }
            
        }
        
        if (inString || inChar)
        {
            throw std::runtime_error( "Unclosed string" );
        }

        if (!commentStack.empty()) {
            throw std::runtime_error( "Unclosed block comment '/*'" );
        }
    }


    static std::string cleanCode(const std::string& code) 
    {
        std::regex blockComment(R"(/\*[\s\S]*?\*/)");
        std::regex lineComment(R"(//[^\n]*)");
        
        std::string result = code;
        result = std::regex_replace(result, blockComment, "");
        
        result = std::regex_replace(result, lineComment, "");
        result = std::regex_replace(result, std::regex("\t"), " ");
        result = std::regex_replace(result, std::regex("\\*"), " *");
        result = std::regex_replace(result, std::regex(" +"), " ");
        result = std::regex_replace(result, std::regex("^\\s+|\\s+$"), "", std::regex_constants::match_default);
        result = std::regex_replace(result, std::regex("\n\\s*\n"), "\n");

        return result;
    }
};