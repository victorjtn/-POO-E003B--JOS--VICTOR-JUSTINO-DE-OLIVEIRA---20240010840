#include <iostream>
#include <stdexcept>
#include <string>
#include <array>
#include <vector>

using std::cout;
using std::cerr;
using std::endl;
using std::string;
using std::ostream;
using std::to_string;

// ============
// ENUMERACAO DE ESTADOS
// ============
enum class Estado { PENDENTE, EM_ANDAMENTO, CONCLUIDA };

string estadoToString(Estado e) {
    switch (e) {
        case Estado::PENDENTE:      return "PENDENTE";
        case Estado::EM_ANDAMENTO: return "EM ANDAMENTO";
        case Estado::CONCLUIDA:    return "CONCLUIDA";
        default:                   return "DESCONHECIDO";
    }
}

// ============
// CLASSE BASE DE EXCECAO
// ============
class TaskException : public std::exception {
protected:
    string mensagem;
public:
    explicit TaskException(const string& msg) : mensagem(msg) {}
    const char* what() const noexcept override {
        return mensagem.c_str();
    }
};

// ============
// ITEM (a): EXCECOES DERIVADAS
// ============

class TaskNotFoundException : public TaskException {
    int id;
public:
    TaskNotFoundException(int id) 
        : TaskException("Tarefa nao encontrada: ID " + to_string(id)), id(id) {}
    int getId() const noexcept { return id; }
};

class DuplicateTaskException : public TaskException {
    int id;
public:
    DuplicateTaskException(int id) 
        : TaskException("Tarefa duplicada: ID " + to_string(id)), id(id) {}
    int getId() const noexcept { return id; }
};

class InvalidStateTransitionException : public TaskException {
    Estado atual, destino;
public:
    InvalidStateTransitionException(Estado a, Estado d) 
        : TaskException("Transicao invalida: " + estadoToString(a) + " -> " + estadoToString(d)),
          atual(a), destino(d) {}
    Estado getEstadoAtual() const noexcept { return atual; }
    Estado getEstadoDestino() const noexcept { return destino; }
};

// ============
// CLASSE RAII: LogOperacao
// ============
class LogOperacao {
    string operacao;
public:
    explicit LogOperacao(const string& op) : operacao(op) {
        cout << "[LOG] Iniciando: " << operacao << endl;
    }
    ~LogOperacao() {
        cout << "[LOG] Finalizando: " << operacao << endl;
    }
};

// ============
// CLASSE Tarefa
// ============
class Tarefa {
    int id;
    string titulo;
    Estado estado;
public:
    Tarefa(int id = 0, const string& titulo = "") 
        : id(id), titulo(titulo), estado(Estado::PENDENTE) {}

    int getId() const { return id; }
    string getTitulo() const { return titulo; }
    Estado getEstado() const { return estado; }
    
    // Para implementar a garantia forte, precisamos alterar o estado
    void setEstado(Estado e) { estado = e; }

    void iniciar() {
        if (estado != Estado::PENDENTE) 
            throw InvalidStateTransitionException(estado, Estado::EM_ANDAMENTO);
        estado = Estado::EM_ANDAMENTO;
    }

    void concluir() {
        if (estado != Estado::EM_ANDAMENTO) 
            throw InvalidStateTransitionException(estado, Estado::CONCLUIDA);
        estado = Estado::CONCLUIDA;
    }

    friend ostream& operator<<(ostream& os, const Tarefa& t) {
        os << "[" << t.id << "] " << t.titulo << " (" << estadoToString(t.estado) << ")";
        return os;
    }
};

// ============
// CLASSE GerenciadorTarefas
// ============
class GerenciadorTarefas {
    static const int MAX_TAREFAS = 10;
    std::array<Tarefa, MAX_TAREFAS> tarefas;
    int quantidade;

public:
    GerenciadorTarefas() : quantidade(0) {}

    void adicionar(const Tarefa& t) {
        if (quantidade >= MAX_TAREFAS) 
            throw std::overflow_error("Gerenciador cheio");
        
        for (int i = 0; i < quantidade; ++i) {
            if (tarefas[i].getId() == t.getId()) 
                throw DuplicateTaskException(t.getId());
        }
        tarefas[quantidade++] = t;
        cout << "Tarefa adicionada: " << t << endl;
    }

    Tarefa& buscar(int id) {
        for (int i = 0; i < quantidade; ++i) {
            if (tarefas[i].getId() == id) return tarefas[i];
        }
        throw TaskNotFoundException(id);
    }

    void avancarEstado(int id) {
        Tarefa& t = buscar(id);
        LogOperacao log("Avancar tarefa " + to_string(id));
        
        // Salvaguarda para Garantia Forte
        Estado estadoOriginal = t.getEstado();

        try {
            if (estadoOriginal == Estado::PENDENTE) {
                t.iniciar();
            } else if (estadoOriginal == Estado::EM_ANDAMENTO) {
                t.concluir();
            } else {
                throw InvalidStateTransitionException(Estado::CONCLUIDA, Estado::CONCLUIDA);
            }
        } catch (...) {
            // Restaura o estado original em caso de erro (Garantia Forte)
            t.setEstado(estadoOriginal);
            throw; // Relança a exceção
        }
    }

    void listar() const {
        cout << "=== Listando tarefas ===" << endl;
        for (int i = 0; i < quantidade; ++i) {
            cout << tarefas[i] << endl;
        }
    }
};

// ============
// ITEM (c): Main e Respostas
// ============

int main() {
    GerenciadorTarefas gerenciador;

    // 1. Adicionar tarefas e testar duplicidade
    try {
        cout << "Adicionando tarefas..." << endl;
        gerenciador.adicionar(Tarefa(1, "Implementar login"));
        gerenciador.adicionar(Tarefa(2, "Corrigir bug #42"));
        gerenciador.adicionar(Tarefa(3, "Escrever testes"));
        gerenciador.adicionar(Tarefa(1, "Tarefa Duplicada")); // Deve falhar
    } catch (const TaskException& e) {
        cerr << "Erro: " << e.what() << endl;
    }

    // 2. Listar
    gerenciador.listar();

    // 3. Avancar estado
    try {
        cout << "\n=== Avancando estados ===" << endl;
        gerenciador.avancarEstado(1); // PENDENTE -> EM_ANDAMENTO
        cout << "Tarefa 1 agora: " << estadoToString(gerenciador.buscar(1).getEstado()) << endl;
        gerenciador.avancarEstado(1); // EM_ANDAMENTO -> CONCLUIDA
        cout << "Tarefa 1 agora: " << estadoToString(gerenciador.buscar(1).getEstado()) << endl;
    } catch (const TaskException& e) {
        cerr << "Erro inesperado: " << e.what() << endl;
    }

    // 4. Tentar avancar tarefa ja concluida
    try {
        cout << "\n=== Tentando avancar tarefa ja concluida ===" << endl;
        gerenciador.avancarEstado(1);
    } catch (const InvalidStateTransitionException& e) {
        cerr << "Erro de transicao: " << e.what() << endl;
        cerr << "Estado atual: " << estadoToString(e.getEstadoAtual()) 
             << " | Estado destino: " << estadoToString(e.getEstadoDestino()) << endl;
    }

    // 5. Buscar inexistente
    try {
        cout << "\nBuscando tarefa inexistente..." << endl;
        gerenciador.buscar(99);
    } catch (const TaskNotFoundException& e) {
        cerr << "Erro: " << e.what() << endl;
        cerr << "ID buscado: " << e.getId() << endl;
    }

    // 6 e 7. Captura polimorfica e Relancamento
    cout << "\n=== Captura polimorfica com relancamento ===" << endl;
    try {
        try {
            gerenciador.avancarEstado(1); // Vai lancar InvalidStateTransition
        } catch (const InvalidStateTransitionException& e) {
            cout << "[Captura especifica] " << e.what() << endl;
            throw; // Relançamento
        }
    } catch (const TaskException& e) {
        cout << "[Relancamento capturado] Erro geral: " << e.what() << endl;
    } catch (...) {
        cout << "Erro desconhecido capturado." << endl;
    }

    /* c.2) RESPOSTA: Capturamos por referência constante (const TaskException&) para evitar o "Object Slicing" 
       (fatiamento de objeto). Se capturássemos por valor (TaskException e), as informações das classes derivadas 
       (como o ID de TaskNotFoundException) seriam perdidas, pois apenas a parte da classe base seria copiada.
       A referência também evita cópias desnecessárias e garante o funcionamento do polimorfismo no what().
    */

    /*
       c.3) RESPOSTA: Stack Unwinding (desenrolamento da pilha) é o processo onde o C++ limpa a memória e 
       chama os destruidores de objetos locais automáticos quando uma exceção é lançada e o controle 
       sai de um bloco. No programa, ocorre dentro de avancarEstado(). Quando t.iniciar() ou t.concluir() 
       lançam exceção, o destruidor de LogOperacao é chamado automaticamente antes do catch, garantindo 
       que o log de "Finalizando" seja impresso mesmo em caso de erro.
    */

    return 0;
}