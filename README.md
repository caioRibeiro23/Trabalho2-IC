# Trabalho 2 — F-CVRP

DCC136, Inteligência Computacional, UFJF, 2026.3.  
Caio Ribeiro e Vinicius Campos.

Método planejado: solução gulosa, seguida por um ciclo de Recozido Simulado e
Busca Tabu. As instâncias são as de Bernardino e Paias:
https://familytsp.rd.ciencias.ulisboa.pt/cftsp-instances/

## Estrutura

- `include/instance.hpp` declara a instância e a interface de leitura.
- `include/solution.hpp` declara a solução e as funções de custo.
- `include/constructive.hpp` declara a construção gulosa.
- `include/operators.hpp` declara Relocate, Swap, 2-opt e In-Out.
- `include/search.hpp` declara Recozido Simulado, Busca Tabu e o ciclo híbrido.
- `src/` contém as implementações correspondentes e o programa principal.
- `experiments/run.cpp` é o ponto de entrada dos experimentos.
- `tests/test_example.cpp` mantém o exemplo das três famílias.
- `CMakeLists.txt` configura a compilação com CMake e C++17.

As funções do algoritmo permanecem sem implementação. Seus corpos lançam
`std::logic_error` (ou exibem uma mensagem nos pontos de entrada) para indicar
essa condição.

## Compilar e executar

É necessário ter:
- Compilador C++17 (MinGW ou MSVC).
- CMake 3.16 ou superior.
- GNU Make (`mingw32-make`), caso utilize MinGW.

### 1. Configurar o projeto

No terminal, dentro da pasta raiz do projeto, execute:

**Windows (MinGW):**

```powershell
cmake -S . -B build -G "MinGW Makefiles"
```

**Windows (Visual Studio):**

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
```

### 2. Compilar

```powershell
cmake --build build
```

Para compilar em modo Release com Visual Studio:

```powershell
cmake --build build --config Release
```

### 3. Executar os programas

Após a compilação, os executáveis estarão na pasta `build`.

**Programa principal:**

Recebe como argumento o caminho de uma instância:

```powershell
.\build\f_cvrp_main.exe caminho\da\instancia.txt
```

Exemplo:

```powershell
.\build\f_cvrp_main.exe instances\exemplo.txt
```

**Executar os experimentos:**

```powershell
.\build\f_cvrp_experiments.exe
```

**Executar o exemplo das três famílias:**

```powershell
.\build\f_cvrp_example.exe
```

> **Observação:** os algoritmos ainda não foram implementados. Portanto, os executáveis servem para verificar a estrutura do projeto e informar quais funcionalidades ainda estão pendentes.

### 4. Recompilar após alterações

Sempre que modificar algum arquivo do projeto, execute:

```powershell
cmake --build build
```

Não é necessário executar novamente a configuração do CMake, exceto quando houver alterações na configuração de compilação ou no `CMakeLists.txt`.
