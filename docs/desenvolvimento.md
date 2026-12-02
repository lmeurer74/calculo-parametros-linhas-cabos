# Guia de Desenvolvimento, Compilação e Contribuição

Instruções destinadas a engenheiros e desenvolvedores que desejam compilar o código-fonte, editar o layout visual, estender os modelos físicos ou contribuir com o projeto.

* [Voltar ao README Principal](../README.md)

---

## 1. Requisitos e Ambiente de Compilação

O projeto utiliza compilação nativa **100% estática** no Windows via **MSYS2 / MinGW-w64 (ambiente UCRT64)**, produzindo um executável único (`line_calc_gui.exe`) livre de dependências de DLLs externas.

### Ferramentas e Pacotes Necessários
1. Instale o [MSYS2](https://www.msys2.org/) em sua estação Windows x64.
2. Abra o terminal **MSYS2 UCRT64** e instale o compilador GCC C++17, a biblioteca estática `wxWidgets 3.2`, o `CMake` e o `Make`:

```bash
pacman -Syu
pacman -S mingw-w64-ucrt-x86_64-gcc \
          mingw-w64-ucrt-x86_64-wxwidgets3.2-msw \
          mingw-w64-ucrt-x86_64-cmake \
          make
```

3. *(Opcional — apenas para remodelar telas visualmente)*: instale o [wxUiEditor](https://github.com/KeyWorksRW/wxUiEditor) para editar o arquivo `LineCalcGUI.wxui`.

---

## 2. Compilando o Projeto

### 2.1 Via GNU Makefile (Recomendado)

No terminal **MSYS2 UCRT64**, posicionado na pasta raiz do repositório:

```bash
make -j8
```

* O Makefile consulta automaticamente `wx-config --static`, compila os recursos nativos Win32 (`src/resources.rc` e `src/app_icon.ico`), rastreia dependências de cabeçalhos (`-MMD -MP`) e gera o binário final em `build/line_calc_gui.exe`.
* Para limpar os objetos intermediários:
  ```bash
  make clean
  ```

### 2.2 Via CMake

```bash
mkdir build_cmake
cd build_cmake
cmake -G "MinGW Makefiles" ..
cmake --build . -j8
```

O `CMakeLists.txt` constrói primeiro a biblioteca estática desacoplada `line_calc_core` e, em seguida, vincula o executável gráfico `line_calc_gui` removendo definições dinâmicas (`-UWXUSINGDLL`) e aplicando `-static -static-libgcc -static-libstdc++`.

---

## 3. Manutenção da Interface Gráfica (`wxUiEditor`)

A definição declarativa das telas principais encontra-se no arquivo `LineCalcGUI.wxui`:

1. Abra `LineCalcGUI.wxui` no **wxUiEditor** para ajustar *sizers*, rótulos ou controles.
2. Gere os arquivos C++ base pela interface do programa ou via linha de comando:
   ```powershell
   & "C:\Program Files\wxUiEditor\bin\wxUiEditor.exe" --gen_cpp LineCalcGUI.wxui
   ```
3. Esse comando atualiza `src/MainFrameBase.h/.cpp` e `src/ConductorPickerDialogBase.h/.cpp`.
4. **Regra importante:** nunca implemente lógica de cálculo ou tratamento de eventos diretamente nos arquivos `*Base.*`; implemente sempre nas classes derivadas `MainFrame` e `ConductorPickerDialog` (e lembre-se de manter o cabeçalho de licença GPLv3 no topo caso os arquivos base sejam regerados).

---

## 4. Convenções de Código e Boas Práticas do Projeto

* **Padrão da Linguagem:** C++17 estrito (`-std=c++17 -Wall -Wextra`), mantendo zero avisos de compilação (*zero warnings*).
* **Idioma:** todo texto voltado ao usuário (rótulos, dicas de ferramentas, mensagens de erro e relatórios), bem como comentários explicativos no código-fonte, deve ser redigido em **Português do Brasil (`pt-BR`)** com codificação UTF-8.
* **Isolamento do Motor Numérico:** nenhum cabeçalho do `wxWidgets` (`<wx/...>`) deve ser incluído nos módulos do núcleo matemático (`Types`, `InputData`, `ConductorModel`, `LineGeometry`, `SymmetricalComponents`, `LineParameters`, `ProjectSerializer`, `ReportGenerator`, `ConductorCatalogManager`).
* **Unidades Internas:** dentro das rotinas eletromagnéticas e térmicas, converta grandezas geométricas para unidades coerentes do Sistema Internacional ($\text{m}$, $\Omega/\text{m}$, $\text{F/m}$, $\text{W/m}$, $\text{K}\cdot\text{m/W}$) antes de aplicar equações logarítmicas ou diferenciais, convertendo de volta às unidades práticas de engenharia ($\Omega/\text{km}$, $\text{nF/km}$, $\mu\text{S/km}$, $\text{kA}$) na consolidação dos resultados.
* **Licenciamento nos Arquivos-Fonte:** todo novo arquivo `.hpp`, `.h` ou `.cpp` deve iniciar com o cabeçalho curto padrão identificando o projeto, autoria e licença **GNU GPLv3**.

---

## 5. Geração do Pacote Portátil de Distribuição

Para montar uma nova versão do pacote `.zip` em `dist/`:

1. Compile o binário estático (`make -j8`).
2. Reúna em uma pasta limpa:
   * `line_calc_gui.exe`
   * `LICENSE`
   * `LEIAME.txt`
   * Subpasta `data/` contendo os três arquivos `.csv` (`condutores_nus_pararaios.csv`, `cabos_protegidos_compacta.csv` e `cabos_isolados_subterraneos.csv`).
3. Compacte em formato `.zip` dentro de `dist/` e remova o diretório temporário `build/`.

---

## 6. Transparência sobre Autoria e Apoio de Inteligência Artificial

O projeto foi concebido e desenvolvido por **Luciano Meurer**.

Durante o desenvolvimento foram utilizadas ferramentas de Inteligência Artificial como apoio à análise de código, resolução de problemas, geração de sugestões e revisão técnica.

Todo o código-fonte, as formulações de engenharia e os resultados numéricos foram revisados, adaptados e validados pelo autor.

---

## 7. Como Contribuir

Contribuições técnicas são bem-vindas sob os termos da licença **GNU GPLv3**:

1. Realize um *fork* do repositório oficial e crie uma *branch* descritiva para a melhoria ou correção (`git checkout -b melhoria/nome-do-recurso`).
2. Ao adicionar novos condutores aos catálogos em `data/*.csv`, utilize ponto (`.`) como separador decimal interno, ponto-e-vírgula (`;`) como delimitador de colunas, codificação UTF-8 com BOM e dados oriundos de normas técnicas ou folhas de dados oficiais de fabricantes.
3. Certifique-se de que a compilação estática ocorre sem erros ou *warnings* (`make clean && make -j8`).
4. Abra um *Pull Request* descrevendo claramente a motivação técnica, a referência normativa/bibliográfica utilizada e exemplos de validação.
