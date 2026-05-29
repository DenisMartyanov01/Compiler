#include <iostream>

#include "FileCodeCleaner.h"
#include "LexAnalyzer.h"
#include "TokenParser.h"
#include "SemanticAnalyzer.h"

int main() 
{
    try 
    {
        std::string inputFile = "/home/user/Desktop/untitled/test.cpp";
        std::string code = FileCodeCleaner::readFile(inputFile);

        FileCodeCleaner::checkUnclosedComments(code);

        std::string cleanedCode = FileCodeCleaner::cleanCode(code);

        FileCodeCleaner::checkForbiddenChars(cleanedCode);

        std::vector<Token> tokens {};

        int ind = 0;

        for (auto& i : LexAnalyzer::SplitCode(cleanedCode))
        {
            tokens.push_back(Token{.type = i.second, .value=i.first, .position=ind});

            std::cout << "{ " << i.first << ", " << i.second << "  " << ind << " }, ";

            ind++;
        }      
        std::cout << "\n\n";

        Parser parser(tokens);

        auto ast = parser.parse();
        
        ast->print();
        std::cout << "\n\n";
        
        SemanticAnalyzer sem;
        sem.analyze(ast);

        std::cout << "Name\tType\tDeclared\tInitialized\n";
        for (const auto& sym : sem.getSymbolTable()) {
            std::cout << sym.name << "\t" << sym.type << "\t"
                        << (sym.declared ? "yes" : "no") << "\t"
                        << (sym.initialized ? "yes" : "no") << "\n";
        }

        std::cout << "\n\n";
        int i = 0;
        for (const auto& triad : sem.getTriads()) {
            std::cout << i++ << ")\t(" << triad.op << ", " << triad.arg1 << ", " << triad.arg2 << ")\n";
        }
        
    } 
    catch (const std::exception& e) 
    {
        std::cout << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
