#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <vector>
#include <set>
using namespace std;


//Lembrar de documentar esse código antes de enviar pro prof, Luís do futuro
class GLCMaker
{


    public:
        struct GLC
        {
            vector<string> Rules;
            vector<vector<string>> Variables; //wtf, criei o vetor como int

        };

    GLC glcReader(string filePath)
    {
        GLC glc;
        ifstream file(filePath);

        if (!file.is_open())
        {
            cerr << "Deu erro ao abrir o arquivo: " << filePath << endl;
            return glc;
        }

        for (string line; getline(file, line);)
        {
            stringstream ss(line);


            string left;

            if (!(ss >> left)) continue;      
            
            

            string alt;
            while (ss >> alt)                    
            {
                vector<string> prod;
                if (alt == "λ")
                {
                    prod.push_back("λ");
                }
                else
                {
                    for (char c : alt)            
                        prod.push_back(string(1, c));
                }

                glc.Rules.push_back(left);


                glc.Variables.push_back(prod);
            }
        }
        return glc;
    }


    set<string> findNullable(const GLC& g)
    {
        set<string> nullable;
        bool changed = true;

        while (changed)
        {
            changed = false;
            for (int i = 0; i < g.Rules.size(); i++)
            {
                if (nullable.count(g.Rules[i])) continue;

                bool allNullable = true;
                
                for (const string& s : g.Variables[i])
                {
                    if (s != "λ" && !nullable.count(s))
                    {
                        allNullable = false;
                        break;
                    }
                }

                if (allNullable)
                {
                    nullable.insert(g.Rules[i]);
                    changed = true;
                }
            }
        }
        return nullable;
    }



    GLC removeLambda()
    {
        GLC glc = glcReader("D:\\Desktop\\LFA\\glc.txt"); //Talvez colocar um construtor para gerar seria interessante

        set<string> removeThis = findNullable(glc);

        GLC glcWhithoutLambda;


        for(int i = 0; i < glc.Rules.size(); i++)
        {
            vector<string> body;
            for(const string s: glc.Variables[i])
            {
                if(s != "λ") body.push_back(s);
            }
            
            vector<size_t> position;
            for(int j = 0; j < body.size(); j++)
            {
                if(removeThis.count(body[j])) position.push_back(j);
            }

            for(int m = 0; m < (1u << position.size()); m++)
            {
                vector<string> productionwithoutlambda;
                for(int j = 0; j<body.size(); j++)
                {
                    bool verify = false;
                    for(int k = 0; k < position.size(); k++)
                    {
                        if(position[k] == j && (m & (1u << k))) verify = true;
                    }
                    if(!verify) productionwithoutlambda.push_back(body[j]);
                }

                if(productionwithoutlambda.empty())
                {
                    continue;
                }

                glcWhithoutLambda.Rules.push_back(glc.Rules[i]);
                glcWhithoutLambda.Variables.push_back(productionwithoutlambda);
            }    


        }
        
        return glcWhithoutLambda;
    
    }

    GLC removeUnitRules()
    {
        GLC glc = removeLambda();
        GLC result;
        vector<string> unit;

        set<string> vars(glc.Rules.begin(), glc.Rules.end());
        
        
        for(const string& s : vars)
        {
            set<string> closure = {s};
            bool unitElements = true;
            while(unitElements)
            {
                unitElements = false;

                for (size_t i = 0; i < glc.Rules.size(); i++)
                {
                    if (closure.count(glc.Rules[i]) && glc.Variables[i].size() == 1 && vars.count(glc.Variables[i][0]) && !closure.count(glc.Variables[i][0]))
                    {
                        closure.insert(glc.Variables[i][0]);

                        unitElements = true;
                    }
                }
            }


            for (const string& B : closure)
            {
                for (size_t i = 0; i < glc.Rules.size(); i++)
                {
                    if (glc.Rules[i] != B) continue;

                    bool isUnit = glc.Variables[i].size() == 1 &&
                                vars.count(glc.Variables[i][0]);
                    if (!isUnit)
                    {
                        result.Rules.push_back(s);
                        result.Variables.push_back(glc.Variables[i]);
                    }
                }
            }
        }

        return result;
    }



    void uselessRules()
    {

    }

    GLC terminalRulesGenerator(GLC& glc)
    {
        set<char> newRules;

        GLC newGLC;
        //Identificação de terminais!
        for(int i = 0; i < glc.Rules.size(); i++)
        {
            for(const string& s : glc.Variables[i])
            {
                if(s.length() == 1)
                {
                    char letter = s[0];
                    if(islower(letter))
                    {
                        newRules.insert(letter);
                    
                    }
                }
            }
        }

        //Inserção das novas regras
        for(const char c: newRules)
        {
            glc.Rules.push_back(string("X") + c);
            vector<string> utility = {string("") + c}; //GAMBIARRA DO KRL DEU CERTO KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK
            glc.Variables.push_back(utility);
        }



        //Remoção de caracteres terminais, quando o tamanho da palavra for maior que 1

        for(int i = 0; i < glc.Rules.size(); i++)
        {
            if(glc.Variables[i].size() < 2) continue;

            for(string& s : glc.Variables[i])
            {
                if(s.length() == 1 && islower(s[0]))
                {
                    s = "X" + s;
                }
                    
            }
        }
        return glc;
    }
            

    void printGLC(const GLC& g)
    {
        string actualrule;
        for (int i = 0; i < g.Rules.size(); i++)
        {
            if (actualrule != g.Rules[i])
            {
                if (i > 0) cout << endl;         


                cout << g.Rules[i] << " -> ";
                actualrule = g.Rules[i];
            }
            else
            {
                cout << " | ";                  
            }

            for (const string& s : g.Variables[i])
                cout << s;
        }
        cout << endl;
    }
            
};


int main() //Testes
{

    GLCMaker glcMaker;

    GLCMaker::GLC result = glcMaker.removeUnitRules();

    
    GLCMaker::GLC result2 = glcMaker.terminalRulesGenerator(result);

    glcMaker.printGLC(result2);


    return 0;
}
