# Arquitetura de Software

Este documento descreve a organização interna do código-fonte C++17, o desacoplamento entre motor numérico e interface gráfica, o modelo de persistência de dados e a estrutura dos subsistemas auxiliares.

* [Voltar ao README Principal](../README.md)

---

## 1. Visão em Camadas e Desacoplamento

O projeto adota separação estrita entre o **Núcleo Numérico de Engenharia (`line_calc_core`)** — escrito integralmente em C++17 padrão sem qualquer dependência de bibliotecas gráficas — e a **Camada de Interface Gráfica (`wxWidgets 3.2`)**:

```mermaid
flowchart LR
    subgraph GUI["Camada de Apresentação Desktop (wxWidgets 3.2)"]
        App["AppMain\n(wxApp / CLI .seproj)"]
        MFBase["MainFrameBase\nConductorPickerDialogBase\n(Gerados via wxUiEditor)"]
        MF["MainFrame\n(Controle de Abas e Eventos)"]
        CPD["ConductorPickerDialog\n(Busca, Edição e Gravação CSV)"]
        GVD["GeometryViewerDialog\n(Canvas Vetorial 2D + Matriz d_ij)"]
        Clip["GridClipboardHelper\n(TSV p/ Excel + Exportação CSV)"]
    end

    subgraph Core["Núcleo Numérico e Persistência (C++17 Puro)"]
        ID["InputData & Types\n(Estruturas, Matrizes e Kron)"]
        NF["NumberFormat\n(Formatação Decimal Regional)"]
        CCM["ConductorCatalogManager\n(Persistência dos 3 Catálogos CSV)"]
        PS["ProjectSerializer\n(Serialização XML .seproj)"]
        CM["ConductorModel\n(Física, Ampacidade e Curto-Circuito)"]
        LG["LineGeometry\n(Catenária, Feixes e Presets)"]
        LP["LineParameters\n(Dubanton/Deri, Carson, Maxwell)"]
        SC["SymmetricalComponents\n(Fortescue, Z0m e ABCD)"]
        RG["ReportGenerator\n(Memorial Técnico Estruturado)"]
    end

    App --> MF
    MFBase --> MF
    MFBase --> CPD
    MF --> CPD
    MF --> GVD
    MF --> Clip
    MF --> LP
    MF --> PS
    MF --> RG
    MF --> CCM
    CPD --> CCM
    GVD --> LG
    GVD --> CM
    LP --> CM
    LP --> LG
    LP --> SC
    LP --> ID
    RG --> NF
```

Essa arquitetura permite reutilizar os arquivos do núcleo (`Types`, `InputData`, `ConductorModel`, `LineGeometry`, `SymmetricalComponents`, `LineParameters`, `ProjectSerializer`, `ReportGenerator`, `ConductorCatalogManager`) diretamente em aplicações de linha de comando, suítes de testes automatizados ou serviços externos sem vincular o `wxWidgets`.

---

## 2. Organização de Diretórios e Módulos

```text
Calculo_Z_Condutores/
├── assets/
│   ├── diagrams/                        # Diagramas teóricos de engenharia
│   └── screenshots/                     # Capturas das janelas da aplicação
├── data/                                # Base de dados CSV (UTF-8 com BOM, delimitador ';')
│   ├── condutores_nus_pararaios.csv
│   ├── cabos_protegidos_compacta.csv
│   └── cabos_isolados_subterraneos.csv
├── dist/                                # Pacote portátil compilado para distribuição (.zip)
├── docs/                                # Documentação técnica modular
├── src/                                 # Código-fonte C++17 e recursos Win32
├── CMakeLists.txt                       # Configuração de build CMake
├── LICENSE                              # Licença Pública Geral GNU v3.0 (GPLv3)
├── LineCalcGUI.wxui                     # Especificação declarativa de layout (wxUiEditor)
├── Makefile                             # Script de compilação estática GNU Make
└── README.md                            # Apresentação executiva do repositório
```

### Responsabilidade de Cada Unidade em `src/`

| Unidade (`src/`) | Camada | Responsabilidade Técnica |
| :--- | :---: | :--- |
| `Types.hpp` | Núcleo | Tipos `Complex`, matrizes densas `RealMatrix` e `ComplexMatrix`, inversão matricial por Gauss-Jordan com pivotamento parcial e função genérica de Redução de Kron. |
| `InputData.hpp` | Núcleo | Enumerações fortemente tipadas e estruturas de transporte (`ConductorRecord`, `ConductorRowInput`, `SystemInput`, `AmpacityResult`, `ShortCircuitResult`, `SystemCalculationResult`). |
| `NumberFormat.hpp` | Núcleo | Gerenciador de formatação numérica regional (`SystemDefault` via `GetLocaleInfoW`, `CommaPtBr` e `DotIntl`) desacoplado da persistência em disco. |
| `ConductorCatalogManager.hpp/.cpp` | Núcleo | Localização resiliente da pasta `data/`, leitura tolerante a aspas/polegadas (ex.: `3/8"`), parsing numérico invariante a `locale` (`std::locale::classic()`), filtragem multicritério, gravação/atualização em CSV UTF-8 com BOM e recriação automática caso os arquivos não existam. |
| `ConductorModel.hpp/.cpp` | Núcleo | Resolução de campos omitidos (`0 = Auto`), GMR analítico, efeitos pelicular/proximidade ($y_s, y_p$), modelagem de blindagens concêntricas e em fita, ampacidade IEEE 738 e ABNT NBR 11301 / IEC 60287, e curto-circuito IEC 60724 / IEC 60949. |
| `LineGeometry.hpp/.cpp` | Núcleo | Identificação do meio de instalação, cálculo catenário de flecha e altura média equivalente, coordenadas geométricas de feixes ($N$ subcondutores) e geração dos 5 modelos pré-configurados. |
| `SymmetricalComponents.hpp/.cpp` | Núcleo | Balanceamento de transposição ideal, transformação de Fortescue ($0, 1, 2$), acoplamento mútuo homopolar entre circuitos ($Z_{0m}, C_{0m}, Y_{0m}$) e quadripolos distribuídos ABCD ($\pi$-Nominal e Hiperbólico). |
| `LineParameters.hpp/.cpp` | Núcleo | Orquestrador principal do cálculo eletromagnético: montagem das matrizes primitivas $[Z]$ e $[P]$, tratamento de blindagens subterrâneas, redução de feixes e de Kron, e consolidação dos resultados. |
| `ProjectSerializer.hpp/.cpp` | Núcleo | Serialização e desserialização de projetos completos (Abas 1 e 2) em formato XML estruturado UTF-8 (`.seproj`), sem dependência de bibliotecas XML externas. |
| `ReportGenerator.hpp/.cpp` | Núcleo | Geração do Memorial de Cálculo completo em texto monoespaçado formatado em Português do Brasil. |
| `GridClipboardHelper.hpp` | GUI | Utilitário anexado às instâncias de `wxGrid` para cópia tabulada com cabeçalhos (`Ctrl+C` / `Ctrl+Shift+C`), menu de contexto e exportação de tabelas para `.csv`. |
| `MainFrameBase.h/.cpp` e `ConductorPickerDialogBase.h/.cpp` | GUI | Classes visuais base geradas automaticamente pelo `wxUiEditor` a partir de `LineCalcGUI.wxui` (não devem ser editadas manualmente). |
| `MainFrame.h/.cpp` | GUI | Controlador principal: sincronização bidirecional entre `m_rowsData` e as 19 colunas da grade, disparo de cálculos, gerenciamento de projetos `.seproj` e janela institucional `Sobre...`. |
| `ConductorPickerDialog.hpp/.cpp` | GUI | Controlador do diálogo do Catálogo Mestre: pesquisa em tempo real, edição em abas e confirmação contra sobrescrita acidental nos CSVs. |
| `GeometryViewerDialog.hpp/.cpp` | GUI | Renderizador vetorial 2D (`wxAutoBufferedPaintDC`) com transformação mundo-tela, zoom/pan, posicionamento anticolisão de rótulos, paleta por circuito e exportação PNG. |
| `AppMain.cpp` e `resources.rc` | GUI | Inicialização `wxApp`, abertura direta de arquivos `.seproj` via `argv[1]`, ícone multirresolução embutido e metadados Win32 `VERSIONINFO` + manifesto High-DPI. |

---

## 3. Decisões Críticas de Engenharia de Software

1. **Suporte Irrestrito a Caminhos com Acentuação no Windows:**
   Todas as operações de abertura e gravação de arquivos (`std::ifstream` / `std::ofstream` e `std::filesystem`) convertem strings UTF-8 provenientes da interface gráfica por meio de `std::filesystem::u8path`, garantindo operação em diretórios acentuados do Windows (como `Área de Trabalho`, `Cálculo`, `São Paulo`).

2. **Separação entre Representação Interna, Persistência em Disco e Exibição Regional:**
   * Os arquivos `.csv` e `.seproj` gravam números sempre em notação invariante com ponto decimal (`.`) e delimitador ponto-e-vírgula (`;`), assegurando portabilidade entre máquinas de qualquer idioma.
   * A entrada do usuário (`parseDoubleSafe`) aceita indistintamente `.` e `,` utilizando `std::istringstream` com `std::locale::classic()`, impedindo falhas causadas por alterações de `LC_NUMERIC` em diálogos nativos do sistema operacional.
   * A exibição visual passa exclusivamente por `NumberFormat`, respeitando em tempo real a preferência do usuário (SO, Vírgula ou Ponto).

3. **Padrão de Herança para Layout RAD (`wxUiEditor`):**
   Os layouts residem em `LineCalcGUI.wxui`. As classes de aplicação (`MainFrame` e `ConductorPickerDialog`) herdam de `MainFrameBase` e `ConductorPickerDialogBase`, permitindo alterar posicionamentos visuais no `wxUiEditor` e regerar o código C++ base sem sobrescrever regras de negócio.
