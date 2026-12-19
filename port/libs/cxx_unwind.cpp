// A libgcc é construída sem threads e prepara a tabela de desenrolar na
// primeira busca, sem trava: duas tarefas lançando a primeira exceção ao mesmo
// tempo podem não achar o tratador. Uma exceção lançada por um construtor
// global, antes do escalonador, deixa a tabela pronta e só de leitura.
namespace {

// Sem init_priority: um construtor com prioridade roda antes de o crtbegin
// registrar o .eh_frame, e a exceção aborta. O arquivo é ligado antes dos
// objetos do programa que têm construtores globais.
struct UnwindTableWarmUp {
    UnwindTableWarmUp() {
        try {
            throw 0;
        } catch (int) {
        }
    }
};

const UnwindTableWarmUp kWarmUp;

}  // namespace
