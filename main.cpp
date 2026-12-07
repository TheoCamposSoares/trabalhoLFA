#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <queue>
#include <algorithm>
#include <cctype>

using namespace std;

class GLCMaker
{
public:
    struct GLC 
    {
        set<string> variables;
        set<char> terminals;
        string start;
        map<string, vector<vector<string>>> rules;
    };

private:
    bool verbose = false;
    ofstream logFile;

     
    //Documentar depois
    void logGrammar(const string& stage, const GLC& glc)
    {

        if (!verbose) return;


        logFile << "\n=>" << stage << "<=\n";
        writeGrammar(logFile, glc);
    }

    static string clean(const string& s) //remover espaços em branco invisíveis das extremidades
    {

        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == string::npos) return "";    
        size_t b = s.find_last_not_of(" \t\r\n");


        return s.substr(a, b - a + 1);
    }

    static vector<string> division(const string& s, char delimiter)
    {
        vector<string> out;
        string item;
        stringstream ss(s);
        while (getline(ss, item, delimiter)) out.push_back(clean(item));

        return out;
    }

    static bool validVariableName(const string& s)
    {
        if (s.empty() || !isupper(static_cast<unsigned char>(s[0]))) return false;

        if (s.size() == 1) return true;

        if (s[1] != '_' || s.size() == 2) return false;
        for (size_t i = 2; i < s.size(); ++i)
            if (!isdigit(static_cast<unsigned char>(s[i]))) return false;
        return true;
    }

    static string newVariable(GLC& glc, const string& prefix)//Esta função cria, registra e retorna um nome para uma nova variável
    {
        int n = 1;
        string candidate;
        do
        {
            candidate = prefix + "_" + to_string(n++);
        }
        while (glc.variables.count(candidate));
        glc.variables.insert(candidate);
        return candidate;
    }

    static void addProduction(GLC& g, const string& lhs, const vector<string>& rhs)
    {
        auto& alternatives = g.rules[lhs];
        if (find(alternatives.begin(), alternatives.end(), rhs) == alternatives.end())
            alternatives.push_back(rhs);
    }

    static bool isLambda(const vector<string>& rhs) //Serve como verificador da existencia de lambda no lado direito
    {
        return rhs.size() ==1 && rhs[0] == "lambda";

    }

    static bool isUnit(const GLC& glc, const vector<string>& rhs) //Este verifica se há unitarios
    {
        return rhs.size() == 1 && glc.variables.count(rhs[0]);
    }

    static void writeGrammar(ostream& out, const GLC& g) //Essa função formata e imprime a glc no formato esperado
    {

        out << "Var = {";
        bool first = true;


        for (const string& v : g.variables)
        {
            if (!first) out << ", ";
            out << v;
            first = false;
        }
        out << "}\nAlf = {";
        first = true;
        for (char t : g.terminals)
        {
            if (!first) out << ", ";
            out << t;
            first = false;
        }
        out << "}\ninicial: " << g.start << "\nRegras: {\n";
        first = true;
        for (const string& lhs : g.variables)
        
        {
            auto it = g.rules.find(lhs);
            if (it == g.rules.end() || it->second.empty()) continue;

            out << lhs << " -> ";

            for (size_t i = 0; i < it->second.size(); ++i)
            {
                if (i) out << " | ";
                if (it->second[i].empty() || isLambda(it->second[i])) out << "lambda";
                else for (const string& symbol : it->second[i]) out << symbol;

            }
            out << "\n";
        }
        out << "}\n";



    }

    static bool tokenize(const string& text, const GLC& g, vector<string>& tokens, string& error)
    {
        string s;
        for (char c : text) if (!isspace(static_cast<unsigned char>(c))) s += c;
        if (s.empty() || s == "lambda")
        {
            tokens = {"lambda"};
            return true;
        }
        if (s.find("lambda") != string::npos)
        
        {
            error = "a palavra lambda deve aparecer sozinha em uma alternativa";
            return false;
        }


        for (size_t i = 0; i < s.size();)
        {
            if (isupper(static_cast<unsigned char>(s[i])))
            {
                size_t j = i + 1;
                if (j < s.size() && s[j] == '_')
                {
                    ++j;
                    size_t digitStart = j;
                    while (j < s.size() && isdigit(static_cast<unsigned char>(s[j]))) ++j;
                    if (j == digitStart)
                    {
                        error = "nome de variavel mal formado proximo de: " + s.substr(i);
                        return false;
                    }
                }
                string name = s.substr(i, j - i);
                if (!g.variables.count(name))
                {
                    error = "variavel nao declarada: " + name;
                    return false;
                }
                tokens.push_back(name);
                i = j;
            }
            else
            {
                char c = s[i++];
                if (!g.terminals.count(c))
                {
                    error = string("terminal nao declarado: ") + c;
                    return false;
                }
                tokens.push_back(string(1, c));
            }
        }
        return true;
    }

public:
    explicit GLCMaker(bool useVerbose = false, const string& logPath = "") : verbose(useVerbose)
    {
        if (verbose)
        {
            logFile.open(logPath.empty() ? "conversao.log" : logPath);
            if (!logFile) throw runtime_error("naao foi possivel criar o arquivo de log");
        }
    }

    bool readGrammar(const string& path, GLC& g, string& error)
    {
        ifstream file(path);
        if (!file) {
            error = "nao foi possivel abrir o arquivo de entrada: " + path;
            return false;
        }
        string line;
        bool gotVar = false, gotAlf = false, gotStart = false, inRules = false, closedRules = false;
        vector<pair<string, string>> rawRules;
        int lineNumber = 0;
        while (getline(file, line))
        {
            ++lineNumber;
            line = clean(line);
            if (line.empty()) continue;
            if (!inRules && line.rfind("Var", 0) == 0) {
                size_t l = line.find('{'), r = line.find('}');
                if (l == string::npos || r == string::npos || r < l) { error = "linha de variaveis mal formada"; return false; }
                string contents = clean(line.substr(l + 1, r - l - 1));
                if (!contents.empty()) for (string v : division(contents, ','))
                {
                    if (v.empty() || !validVariableName(v)) { error = "nome de variavel invalido: " + v; return false; }
                    if (!g.variables.insert(v).second) { error = "variavel duplicada: " + v; return false; }
                }
                gotVar = true;
            }
            else if (!inRules && line.rfind("Alf", 0) == 0)
            {
                size_t l = line.find('{'), r = line.find('}');
                if (l == string::npos || r == string::npos || r < l) { error = "linha Alf mal formada"; return false; }
                string contents = clean(line.substr(l + 1, r - l - 1));
                if (!contents.empty()) for (string t : division(contents, ',')) {
                    if (t.size() != 1 || isupper(static_cast<unsigned char>(t[0])) || t[0] == '_') { error = "terminal invalido: " + t; return false; }
                    if (!g.terminals.insert(t[0]).second) { error = "terminal duplicado: " + t; return false; }
                }
                gotAlf = true;
            } 
            else if (!inRules && line.rfind("inicial:", 0) == 0)
            {
                g.start = clean(line.substr(8));
                gotStart = true;
            }
            else if (!inRules && line.rfind("Regras:", 0) == 0)
            {
                if (line.find('{') == string::npos) { error = "abertura de Regras ausente"; return false; }
                inRules = true;
                if (line.find('}') != string::npos) closedRules = true;
            }
            else if (inRules && line == "}")
            {
                closedRules = true;
                inRules = false;
            }
            else if (inRules)
            {
                size_t arrow = line.find("->");
                if (arrow == string::npos || line.find("->", arrow + 2) != string::npos) {
                    error = "linha de regra mal formada na linha " + to_string(lineNumber);
                    return false;
                }
                string lhs = clean(line.substr(0, arrow));
                string rhs = clean(line.substr(arrow + 2));
                if (!validVariableName(lhs)) { error = "lado esquerdo invalido na linha " + to_string(lineNumber); return false; }
                rawRules.push_back({lhs, rhs});
            }
            else
            {
                error = "conteudo inesperado na linha " + to_string(lineNumber);
                return false;
            }
        }
        if (!gotVar || !gotAlf || !gotStart || !closedRules) { error = "cabecalho ou bloco Regras incompleto"; return false; }
        for (char t : g.terminals) if (g.variables.count(string(1, t))) { error = "Variaveis e Alfabeto possuem elementto em comum"; return false; }
        if (!g.variables.count(g.start)) { error = "simbolo inicial nao declarado em Var: " + g.start; return false; }
        for (const auto& entry : rawRules)
        {
            const string& lhs = entry.first;
            if (!g.variables.count(lhs)) { error = "variavel do lado esquerdo nao declarada: " + lhs; return false; }
            vector<string> alternatives = division(entry.second, '|');
            if (alternatives.empty()) { error = "regra sem producoes para " + lhs; return false; }
            for (const string& alt : alternatives)
            {
                vector<string> rhs;
                if (!tokenize(alt, g, rhs, error)) { error += " (regra de " + lhs + ")"; return false; }
                addProduction(g, lhs, rhs);
            }
        }
        for (const string& v : g.variables)
        {
            if (!g.rules.count(v)) g.rules[v] = {};
        }
        logGrammar("GRAMATICA DE ENTRADA", g);
        return true;
    }
//SETOR DAS ELIMINAÇÔES GRAMATICAIS
    GLC eliminateLambda(const GLC& input)
    {
        GLC g = input;
        bool startNullable = false;
        set<string> nullable;

        bool changed = true;

        while (changed)
        {

            changed = false;
            for (const string& lhs : g.variables)
            {
                for (const auto& rhs : g.rules.at(lhs))
                {
                    bool all = isLambda(rhs);
                    if (!all) {
                        all = true;
                        for (const string& s : rhs)
                        {
                            if (g.variables.count(s) && nullable.count(s)) continue;
                            all = false; break;
                        }
                    }
                    if (all && !nullable.count(lhs)) { nullable.insert(lhs); changed = true; }
                    
                }
            }
        }
        startNullable = nullable.count(g.start);

        if (startNullable)
        {
            string oldStart = g.start;
            string newStart = newVariable(g, "S");
            g.start = newStart;

            g.rules[newStart] = {{oldStart}, {"lambda"}};
        }

       

        GLC out;
        out.variables = g.variables;
        out.terminals = g.terminals;

        out.start = g.start;

        for (const string& lhs : g.variables) out.rules[lhs] = {};

        for (const string& lhs : g.variables)
        {
            for (const auto& rhs : g.rules[lhs])
            
            {
                if (isLambda(rhs)) continue;

                vector<size_t> nullablePositions;


                for (size_t i = 0; i < rhs.size(); ++i)
                    if (g.variables.count(rhs[i]) && nullable.count(rhs[i])) nullablePositions.push_back(i);


                if (nullablePositions.size() >= sizeof(size_t) * 8) continue;

                size_t combinations = static_cast<size_t>(1) << nullablePositions.size();

                for (size_t a = 0; a < combinations; ++a)
                {
                    
                    vector<string> candidate;

                    for (size_t i = 0; i < rhs.size(); ++i)
                    {

                        bool omit = false;
                        for (size_t bit = 0; bit < nullablePositions.size(); ++bit)
                            if (nullablePositions[bit] == i && (a & (static_cast<size_t>(1) << bit))) { omit = true; break; }

                        if (!omit) candidate.push_back(rhs[i]);
                    }
                    if (!candidate.empty()) addProduction(out, lhs, candidate);
                    else if (lhs == out.start) addProduction(out, lhs, {"lambda"});
                }
            }
        }
        
        if (startNullable) addProduction(out, out.start, {"lambda"});
        logGrammar("ELIMINACAO DE PRODUCOES VAZIAS", out);
        return out;
    }

    GLC eliminateUnit(const GLC& g)
    {
        GLC out;

        out.variables = g.variables; out.terminals = g.terminals; out.start = g.start;

        for (const string& v : g.variables) out.rules[v] = {};
        for (const string& A : g.variables)

        {

            set<string> closure = {A};
            queue<string> q; q.push(A);

            while (!q.empty())
            {
                string current = q.front(); q.pop();

                for (const auto& rhs : g.rules.at(current))
                {
                    if (isUnit(g, rhs) && !closure.count(rhs[0]))
                    {
                        closure.insert(rhs[0]); q.push(rhs[0]);
                    }
                }
            }
            for (const string& B : closure)
            {
                for (const auto& rhs : g.rules.at(B))
                    if (!isUnit(g, rhs)) addProduction(out, A, rhs);
            }
        }
        logGrammar("ELIMINACAO DE PRODUCOES UNITARIAS", out);
        return out;
    }

    GLC eliminateUseless(const GLC& g)
    {
        GLC out = g;
        
        set<string> productive;
        bool changed = true;
        while (changed)
        {
            changed = false;
            for (const string& A : g.variables)
            {
                if (productive.count(A)) continue;
                for (const auto& rhs : g.rules.at(A))
                {
                    if (isLambda(rhs)) { productive.insert(A); changed = true; break; }
                    bool canGenerate = true;

                    for (const string& s : rhs)
                        if (g.variables.count(s) && !productive.count(s)) { canGenerate = false; break; }
                    if (canGenerate) { productive.insert(A); changed = true; break; }
                }
            }
        }
        if (!productive.count(g.start))
        {
            
            out.variables = {g.start};
            out.rules.clear();
            out.rules[g.start] = {};
            logGrammar("ELIMINACAO DE SIMBOLOS INUTEIS - LINGUAGEM VAZIA", out);
            return out;
        }
        
        for (const string& A : g.variables)
        {
            if (!productive.count(A)) continue;
            vector<vector<string>> kept;
            for (const auto& rhs : g.rules.at(A))
            {
                bool valid = true;
                for (const string& s : rhs)
                    if (g.variables.count(s) && !productive.count(s)) { valid = false; break; }
                if (valid) kept.push_back(rhs);
            }
            out.rules[A] = kept;
        }
        for (auto it = out.variables.begin(); it != out.variables.end();)
        {
            if (!productive.count(*it)) it = out.variables.erase(it); else ++it;
        }
       
        set<string> reachable = {out.start};
        queue<string> q; q.push(out.start);

        while (!q.empty())
        {
            string A = q.front(); q.pop();

            for (const auto& rhs : out.rules[A]) for (const string& s : rhs)
                if (out.variables.count(s) && !reachable.count(s)) { reachable.insert(s); q.push(s); }
        }
        for (auto it = out.variables.begin(); it != out.variables.end();)
        {
            if (!reachable.count(*it)) { out.rules.erase(*it); it = out.variables.erase(it); }
            else ++it;
        }

        logGrammar("ELIMINACAO DE SIMBOLOS INUTEIS", out);
        return out;


    }
//Fim do setor
    GLC convertToCNF(const GLC& input) //Converte a glc para forma normal de chomsky
    {
        GLC g = input;
        bool hasProduction = false;



        for (const auto& entry : g.rules) if (!entry.second.empty()) hasProduction = true;
        if (!hasProduction) return g;
        map<char, string> terminalVariable;
        
        for (const string& A : g.variables)
        {

            for (const auto& rhs : g.rules[A]) 
            {
                if (rhs.size() < 2) continue;
                for (const string& s : rhs)
                
                {
                    if (s.size() == 1 && g.terminals.count(s[0]) && !terminalVariable.count(s[0]))
                    {

                        string T = newVariable(g, "T");
                        terminalVariable[s[0]] = T;
                        g.rules[T] = {{s}};
                    }
                }
            }
        }
        
        for (const string& A : vector<string>(g.variables.begin(), g.variables.end()))
        {
            vector<vector<string>> replaced;
            for (auto rhs : g.rules[A])
            {
                if (rhs.size() >= 2) for (string& s : rhs)
                    if (s.size() == 1 && terminalVariable.count(s[0])) s = terminalVariable[s[0]];
                replaced.push_back(rhs);
            }
            g.rules[A] = replaced;

        }
        

        vector<string> originalVariables(g.variables.begin(), g.variables.end());
        for (const string& A : originalVariables)
        {
            vector<vector<string>> newAlternatives;
            for (const auto& rhs : g.rules[A]) {
                if (rhs.size() <= 2) { newAlternatives.push_back(rhs); continue; }
                
                vector<string> helpers;
                for (size_t i = 0; i < rhs.size() - 2; ++i) helpers.push_back(newVariable(g, "X"));
                newAlternatives.push_back({rhs[0], helpers[0]});
                for (size_t i = 0; i < helpers.size(); ++i)
                {
                    if (i + 1 < helpers.size()) g.rules[helpers[i]] = {{rhs[i + 1], helpers[i + 1]}};
                    else g.rules[helpers[i]] = {{rhs[i + 1], rhs[i + 2]}};
                }
            }
            g.rules[A] = newAlternatives;
        }
        logGrammar("CONVERSAO PARA FORMA NORMAL DE CHOMSKY", g);
        return g;
    }

    bool writeGrammarFile(const string& path, const GLC& g, string& error) //Escreve a gramática em um file
    {
        ofstream out(path);
        if (!out) { error = "nao foi possivel criar o arquivo de saida: " + path; return false; }
        writeGrammar(out, g);
        if (!out) { error = "falha ao escrever o arquivo de saida"; return false; }
        return true;
    }
};

int main(int argc, char* argv[])
{
    if (argc != 3 && argc != 4)
    {
        cerr << "Uso: " << argv[0] << " <arquivo_entrada> <arquivo_saida> [--verbose]\n";
        return 1;
    }
    bool verbose = false;
    if (argc == 4)
    {
        if (string(argv[3]) != "--verbose")
        {
            cerr << "Opcao invalida: " << argv[3] << " (use --verbose)\n";
            return 1;
        }
        verbose = true;
    }
    try
    {
        GLCMaker maker(verbose, string(argv[2]) + ".log");
        GLCMaker::GLC grammar;
        string error;
        if (!maker.readGrammar(argv[1], grammar, error)) { cerr << "Erro: " << error << "\n"; return 1; }


        auto noLambda = maker.eliminateLambda(grammar);
        auto noUnit = maker.eliminateUnit(noLambda);
        auto useful = maker.eliminateUseless(noUnit);
        auto fnc = maker.convertToCNF(useful);
        bool hasProduction = false;
        
        for (const auto& entry : fnc.rules) if (!entry.second.empty()) hasProduction = true;
        if (!hasProduction) cout << "A linguagem gerada pela gramatica e vazia.\n";
        if (!maker.writeGrammarFile(argv[2], fnc, error)) { cerr << "Erro: " << error << "\n"; return 1; }
        if (verbose) cout << "Log gerado em: " << argv[2] << ".log\n";
        return 0;
    } 
    catch (const exception& e)
    {
        cerr << "Erro: " << e.what() << "\n";
        return 1;
    }
}
