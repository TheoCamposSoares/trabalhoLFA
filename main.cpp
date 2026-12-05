#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
using namespace std;

class GLCMaker
{
    private:
        struct GLC
        {
            string Rules;
            vector<int> Variables;

        };

    public:

        void glcReader(string filePath)
        {
            ifstream file(filePath);

            if(!file.is_open())
            {
                cerr << "Deu merda na hora de abrir este arquivo: " << filePath << endl;
                return;
                
            }
            
            for(string line; getline(file, line);)
            {
                stringstream lineline(line);
                
                for(string element; getline(lineline, element, ' ');)
                {
                    if(!element.empty())
                    {
                        cout << element << endl;
                    }
                    
                }
            }
        }
};


int main()
{
    GLCMaker glcMaker;

    glcMaker.glcReader("D:\\Desktop\\LFA\\glc.txt");

    return 0;
}
