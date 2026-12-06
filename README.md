# Trabalho 2 — F-CVRP

DCC136, Inteligência Computacional, UFJF, 2026.3.  
Caio Ribeiro e Vinicius Campos.

Método: solução gulosa, seguida por um ciclo de Recozido Simulado e
Busca Tabu. As instâncias são as de Bernardino e Paias:
https://familytsp.rd.ciencias.ulisboa.pt/cftsp-instances/

## Estrutura

- `include/instance.hpp` declara a instância e a interface de leitura.
- `include/solution.hpp` declara a solução e as funções de custo.
- `include/constructive.hpp` declara a construção gulosa.
- `include/operators.hpp` declara Relocate, Swap, 2-opt e In-Out.
- `include/search.hpp` declara Recozido Simulado, Busca Tabu e o ciclo híbrido.
- `src/` contém as implementações correspondentes e o programa principal.
- `experiments/run.cpp` é o ponto de entrada da bateria.
- `CMakeLists.txt` configura a compilação com CMake e C++17.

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

**Programa principal.** Roda uma instância, com 3 ciclos:

```powershell
.\build\f_cvrp_main.exe instances\exemplo.txt
```

**Bateria.** Recebe a pasta das instâncias. Cada arquivo roda com as sementes 1 a 10 e com 6 ciclos. O resumo sai em `resultados/resumo.csv`.

```powershell
.\build\f_cvrp_experiments.exe instances\simetricas
```

A bateria descrita no relatório é essa, com 6 ciclos. O `f_cvrp_main` permanece em 3. Os testes do ciclo usam 1 e 3 ciclos.

### 4. Recompilar após alterações

Sempre que modificar algum arquivo do projeto, execute:

```powershell
cmake --build build
```

Não é necessário executar novamente a configuração do CMake, exceto quando houver alterações na configuração de compilação ou no `CMakeLists.txt`.
