<p align="center">
  <img src="assets/logo.png" alt="Logo - Calculadora de Parâmetros Elétricos de Linhas e Cabos (SEP)" width="150">
</p>

<h1 align="center">Calculadora de Parâmetros Elétricos, Ampacidade e Curto-Circuito de Linhas e Cabos (SEP)</h1>

Aplicação desktop nativa em C++17 para engenharia de Sistemas Elétricos de Potência (SEP), voltada ao cálculo de parâmetros elétricos longitudinais e transversais, redução matricial de Kron, componentes simétricas, acoplamento mútuo entre circuitos, quadripolos distribuídos ABCD, ampacidade térmica em regime permanente e suportabilidade térmica de curto-circuito em linhas aéreas convencionais, redes compactas protegidas e cabos isolados subterrâneos.

![Tela Principal - Topologia, Bases e Grade de Condutores](assets/screenshots/01_aba1_topologia_grade.png)

---

## Principais Capacidades

* **Linhas Aéreas de Transmissão e Subtransmissão:** modelagem de estruturas em circuito simples, duplo ou múltiplo com condutores homogêneos ou heterogêneos na mesma torre.
* **Feixes de Subcondutores e Catenária:** expansão automática de feixes de múltiplos subcondutores (duplo, triangular, quadrado e circular) e cálculo da altura média equivalente por flecha informada ou catenária mecânica.
* **Cabos Para-Raios e OPGW:** suporte a cabos guarda convencionais (aço EHS/HS/SM, Alumoweld) e cabos ópticos OPGW, com aterramento contínuo ou seccionado.
* **Redes Aéreas Compactas Protegidas (Spacer Cable):** modelagem de fases cobertas em XLPE (15 kV, 25 kV e 34,5 kV) sustentadas por cabo mensageiro aterrado.
* **Cabos Isolados Subterrâneos Blindados:** cabos unipolares em XLPE, EPR e HEPR 105 °C (de 3,6/6 kV a 132/230 kV) com neutro concêntrico em fios ou blindagem em fita metálica, instalados diretamente no solo, em eletrodutos enterrados ou em galerias subterrâneas.
* **Redução Matricial de Kron e Componentes Simétricas:** apresentação comparativa de `Z1`, `Z0`, `C1`, `C0`, `Y1`, `Y0` (em unidades físicas e em `pu`) antes e após a eliminação dos condutores aterrados, incluindo acoplamento mútuo homopolar (`Z0m`, `C0m`, `Y0m`).
* **Quadripolos Equivalentes ABCD:** impedância característica (`Zc`), potência natural (`SIL`), constante de propagação (`γ`), modelo π-Nominal e modelo Hiperbólico Exato.
* **Ampacidade e Curto-Circuito:** dimensionamento térmico de corrente admissível contínua na temperatura de projeto e corrente suportável de curto-circuito para condutores e blindagens metálicas (partindo da temperatura ambiente e da temperatura de operação).
* **Catálogo Integrado, Projetos e Visualizador 2D:** banco de dados editável em CSV com 538 condutores cadastrados, salvamento de projetos em XML (`.seproj`), formatação decimal regional (vírgula/ponto), cópia direta de tabelas para Excel e inspeção gráfica 2D da seção transversal com exportação PNG.

---

## Principais Métodos e Normas Implementados

* Equações Modificadas de Carson no Sistema Internacional (W. H. Kersting)
* Método da Profundidade Complexa de Retorno pelo Solo de Dubanton / Deri / Gary (EMTP — H. W. Dommel)
* Coeficientes Eletrostáticos de Potencial de Maxwell e Confinamento Dielétrico Coaxial
* Redução Matricial Analítica de Kron
* Transformação de Componentes Simétricas de Fortescue
* **IEEE Std 738** e **ABNT NBR 5422** (Ampacidade térmica de condutores aéreos nus)
* **ABNT NBR 11301** e **IEC 60287** (Ampacidade térmica de cabos protegidos e isolados subterrâneos e aquecimento mútuo de Kennelly)
* **IEC 60724** (Suportabilidade térmica adiabática de curto-circuito)
* **IEC 60949** (Fator não-adiabático de curto-circuito em blindagens metálicas)
* **ABNT NBR 7270 / 7271 / 16686 / 14074** (Condutores CA, CAA, CAL 1120 e OPGW)
* **ABNT NBR 11873** (Cabos protegidos para redes aéreas compactas de 13,8 kV a 34,5 kV)
* **ABNT NBR 7286 / 7287** e **IEC 60840 / 62067** (Cabos isolados em EPR, HEPR e XLPE de média e alta tensão)

---

## Capturas de Tela

### Condições Ambientais, Ampacidade e Curto-Circuito
![Aba 2 - Condições Ambientais, Ampacidade e Curto-Circuito](assets/screenshots/02_aba2_condicoes_ambientais_termicas.png)

### Quadro Resumo de Circuitos e Memorial de Cálculo
![Aba 3 - Resultados Resumidos e Relatório de Engenharia](assets/screenshots/03_aba3_resultados_relatorio.png)

### Catálogo Mestre de Condutores (538 Cabos em CSV)
![Catálogo Mestre de Condutores](assets/screenshots/04_catalogo_mestre_condutores.png)

### Visualizador Gráfico 2D da Seção Transversal
![Visualizador Gráfico 2D da Seção Transversal](assets/screenshots/05_visualizador_geometria_2d.png)

---

## Download e Execução Portátil

Versão compilada de forma 100% estática para **Windows 10/11 (x64)**, pronta para execução imediata sem necessidade de instalação ou bibliotecas adicionais:

* **[Baixar Pacote Portátil — Calculadora_Parametros_Linhas_Cabos_v1.0.0_Windows_x64.zip](https://github.com/lmeurer74/calculo-parametros-linhas-cabos/raw/main/dist/Calculadora_Parametros_Linhas_Cabos_v1.0.0_Windows_x64.zip)**

1. Extraia o conteúdo do arquivo `.zip` em uma pasta local de sua preferência.
2. Mantenha a subpasta `data/` (com os três catálogos `.csv`) no mesmo diretório do executável `line_calc_gui.exe`.
3. Execute `line_calc_gui.exe`.

---

## Instalação e Compilação

Para compilar o aplicativo a partir do código-fonte no ambiente **MSYS2 MinGW-w64 UCRT64**:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-wxwidgets3.2-msw mingw-w64-ucrt-x86_64-cmake make
make -j8
```

O executável estático será gerado em `build/line_calc_gui.exe`. Instruções detalhadas para CMake e edição de interface constam no [Guia de Desenvolvimento](docs/desenvolvimento.md).

---

## Estrutura do Projeto

```text
Calculo_Z_Condutores/
├── assets/          # Capturas de tela da aplicação e diagramas técnicos
├── data/            # Catálogos CSV de condutores nus/OPGW, rede compacta e subterrâneos
├── dist/            # Pacote portátil compilado para Windows x64 (.zip)
├── docs/            # Documentação técnica modular (manual, teoria, arquitetura e referências)
├── src/             # Código-fonte C++17 (motor numérico e interface wxWidgets 3.2)
├── CMakeLists.txt   # Script de compilação CMake
├── LICENSE          # Texto integral da licença GNU GPLv3
├── LineCalcGUI.wxui # Projeto visual de interface (wxUiEditor)
├── Makefile         # Script de compilação estática GNU Make
└── README.md        # Apresentação geral do projeto
```

---

## Documentação Completa

A documentação detalhada do projeto encontra-se organizada nos seguintes documentos técnicos na pasta `docs/`:

* **[Manual do Usuário](docs/manual_usuario.md):** explicação detalhada de todas as abas, campos, grades, botões, janelas auxiliares e roteiros passo a passo de uso.
* **[Fundamentação Teórica](docs/fundamentacao_teorica.md):** deduções matemáticas e modelagem física de Carson, Dubanton/Deri, Maxwell, Kron, Fortescue, feixes, ampacidade e curto-circuito.
* **[Metodologia de Cálculo](docs/metodologia_calculo.md):** fluxo algorítmico interno do motor numérico, regras para parâmetros automáticos (`0 = Auto`) e matrizes intermediárias.
* **[Arquitetura de Software](docs/arquitetura_software.md):** organização modular das classes, separação entre GUI e núcleo numérico, persistência `.seproj` e estrutura dos catálogos CSV.
* **[Guia de Desenvolvimento](docs/desenvolvimento.md):** dependências, compilação via Make/CMake, uso do `wxUiEditor`, convenções de código e diretrizes de contribuição.
* **[Referências Bibliográficas e Normativas](docs/referencias.md):** relação completa de normas ABNT, IEC, IEEE, ASTM, livros e artigos científicos utilizados.

---

## Autoria e Nota sobre o Desenvolvimento

O projeto foi concebido e desenvolvido por **Luciano Meurer** (Engenheiro Eletricista — `lmeurer74@gmail.com`).

Durante o desenvolvimento foram utilizadas ferramentas de Inteligência Artificial como apoio à análise de código, resolução de problemas, geração de sugestões e revisão técnica.

Todo o código-fonte foi revisado, adaptado e validado pelo autor.

---

## Licença

Este software é distribuído sob os termos da licença **GNU General Public License v3.0 (GPLv3)**. Consulte o arquivo [LICENSE](LICENSE) para o texto legal completo.

* Interface gráfica construída com [wxWidgets](https://wxwidgets.org/) e modelada com [wxUiEditor](https://github.com/KeyWorksRW/wxUiEditor).
