#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
using namespace std;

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



    void removeLambda()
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

 
        for (int i = 0; i < glcWhithoutLambda.Rules.size(); i++)
        {
            cout << glcWhithoutLambda.Rules[i] << " ->";
            for (const string& s : glcWhithoutLambda.Variables[i])
                cout << s;
            cout << endl;
        }    
    
    }
};



int main() //Testes
{
    GLCMaker glcMaker;

    GLCMaker::GLC glc = glcMaker.glcReader("D:\\Desktop\\LFA\\glc.txt");


    glcMaker.removeLambda();

    return 0;
}
