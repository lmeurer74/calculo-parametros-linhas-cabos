# Manual do Usuário e Guia de Operação

Este manual detalha todos os controles, abas, tabelas, janelas auxiliares e procedimentos passo a passo para operar corretamente a **Calculadora de Parâmetros Elétricos, Ampacidade e Curto-Circuito de Linhas e Cabos (SEP)**.

* [Voltar ao README Principal](../README.md)

---

## Sumário

1. [Barra Superior Global de Projeto e Separador Decimal](#1-barra-superior-global-de-projeto-e-separador-decimal)
2. [Aba 1: Topologia, Bases e Grade de Condutores](#2-aba-1-topologia-bases-e-grade-de-condutores)
3. [Aba 2: Condições Ambientais, Ampacidade e Curto-Circuito](#3-aba-2-condições-ambientais-ampacidade-e-curto-circuito)
4. [Aba 3: Resultados Resumidos e Relatório de Engenharia](#4-aba-3-resultados-resumidos-e-relatório-de-engenharia)
5. [Barra Inferior de Ações Principais](#5-barra-inferior-de-ações-principais)
6. [Catálogo Mestre de Condutores (Seleção, Edição e Cadastro CSV)](#6-catálogo-mestre-de-condutores-seleção-edição-e-cadastro-csv)
7. [Visualizador Gráfico 2D da Seção Transversal e Matriz de Distâncias](#7-visualizador-gráfico-2d-da-seção-transversal-e-matriz-de-distâncias)
8. [Roteiros Operacionais Passo a Passo](#8-roteiros-operacionais-passo-a-passo)

---

## 1. Barra Superior Global de Projeto e Separador Decimal

Localizada na faixa superior da janela principal e visível em qualquer aba:

* **Botão `Abrir Projeto...` (`Ctrl+O`):** carrega um arquivo de projeto `.seproj` (ou `.xml`), preenchendo integralmente todos os controles das Abas 1 e 2 e disparando automaticamente o recálculo dos resultados. Também é possível associar a extensão `.seproj` ao executável `line_calc_gui.exe` no Windows Explorer para abrir estudos com duplo clique.
* **Botão `Salvar Projeto...` (`Ctrl+S`):** sincroniza os cálculos atuais e salva exclusivamente os dados de entrada (Abas 1 e 2, incluindo todas as propriedades internas de isolação/blindagem de cada condutor) em um arquivo compacto XML UTF-8 (`.seproj`), sem gravar o texto do relatório (que é regenerado ao reabrir o projeto). Suporta gravação normal em caminhos com acentuação (ex.: `Área de Trabalho`).
* **Campo `Título`:** descrição textual do estudo impressa no cabeçalho do Memorial de Cálculo.
* **Lista Suspensa `Decimal`:** alterna instantaneamente o separador decimal de todas as grades, caixas de texto e relatórios:
  * `Padrão do Sistema (SO)`: detecta a configuração regional do Windows (vírgula `,` no Brasil).
  * `Vírgula (12,34)`: fixa a notação ABNT.
  * `Ponto (12.34)`: fixa a notação internacional (útil para copiar dados para Python, MATLAB ou ATP/EMTP).
  * *Flexibilidade na digitação:* o usuário pode digitar tanto vírgula quanto ponto em qualquer campo numérico, independentemente do modo de exibição ativo.

---

## 2. Aba 1: Topologia, Bases e Grade de Condutores

![Aba 1 - Topologia, Bases e Grade de Condutores](../assets/screenshots/01_aba1_topologia_grade.png)

### 2.1 Quadro Superior: Parâmetros Elétricos do Sistema, Bases e Critério de Flecha

| Controle na Tela | Unidade | Tipo | Finalidade e Forma de Preenchimento |
| :--- | :---: | :--- | :--- |
| **Frequência f** | `Hz` | Numérico (`> 0`) | Frequência industrial da rede (`60,0` Hz ou `50,0` Hz). |
| **Tensão Base Vbase** | `kV` | Numérico (`> 0`) | Tensão nominal fase-fase eficaz usada para valores em `pu`, cálculo de `SIL` e tensão fase-terra $U_0 = V_{\text{base}}/\sqrt{3}$. |
| **Potência Base Sbase** | `MVA` | Numérico (`> 0`) | Potência trifásica de base (padrão `100,0` MVA), definindo $Z_{\text{base}} = V_{\text{base}}^2 / S_{\text{base}}$. |
| **Comprimento Linha L** | `km` | Numérico (`> 0`) | Extensão total do circuito para obtenção dos totais integrados e quadripolos ABCD. |
| **Vão Médio Lvão** | `m` | Numérico (`> 0`) | Extensão média do vão regulador entre estruturas aéreas consecutivas. Empregado no cálculo mecânico automático de flecha. |
| **Resistiv. Solo $\rho$** | `Ω·m` | Numérico (`> 0`) | Resistividade elétrica homogênea do solo (ex.: `100,0` a `1000,0` $\Omega\cdot\text{m}$). |
| **Retorno pela Terra** | — | Combo | Seleciona entre `Dubanton / Deri (Profundidade Complexa)` (padrão EMTP) e `Carson Modificado no SI (Kersting)`. |
| **Linha Idealmente Transposta** | — | Checkbox | Marcado: balanceia ciclicamente as impedâncias e capacitâncias próprias/mútuas de cada circuito. Desmarcado: preserva a assimetria geométrica real. |
| **Calcular Flecha Mecanicamente (pela Tração e Vão)** | — | Checkbox | Desmarcado: utiliza os valores de flecha digitados manualmente na coluna `Flecha [m]`. Marcado: calcula a catenária $f = (w \cdot L_{\text{vão}}^2)/(8 \cdot T)$ e preenche automaticamente a coluna `Flecha [m]` destacando-a em verde-claro. |

### 2.2 Barra de Ferramentas da Grade de Condutores

* **`Topologia Exemplo` + `Carregar Modelo`:** preenche rapidamente a grade com um dos 5 projetos de referência (LT 230 kV Circuito Simples, LT 230 kV Circuito Duplo Heterogêneo, Rede Compacta 15 kV Spacer, Subterrâneo 15 kV em Trifólio Diretamente Enterrado, ou Galeria Subterrânea 15 kV em Formação Plana).
* **`+ Adicionar Linha` / `Duplicar Linha` / `- Remover`:** inserem, clonam ou removem condutores na estrutura.
* **`Selecionar Cabo...`:** abre o Catálogo Mestre para a linha selecionada (mesmo efeito do **duplo clique** na coluna `Nome do Condutor`). Em condutores de fase, oferece replicação automática do cabo escolhido para as demais fases do mesmo circuito.
* **`Visualizar Geometria...`:** abre o Visualizador Gráfico 2D da seção transversal e matriz de distâncias.

### 2.3 Especificação das 19 Colunas da Grade Principal de Condutores

| Nº | Nome da Coluna | Unidade | Opções / Formato | Descrição Funcional |
| :---: | :--- | :---: | :--- | :--- |
| 1 | **Circuito** | Inteiro | `1, 2, 3...` ou `0` | Número do circuito trifásico (`1, 2...` para fases; `0` para guardas, mensageiros e neutros). |
| 2 | **Função / Fase** | — | `Fase A`, `Fase B`, `Fase C`, `Guarda / Para-Raios`, `Mensageiro (Compacta)`, `Neutro Aterrado` | Define o papel elétrico do condutor na montagem matricial e na extração de componentes simétricas. |
| 3 | **Família do Cabo** | — | `Aéreo Nu / Guarda`, `Protegido (Rede Compacta)`, `Isolado Subterrâneo` | Determina o modelo eletrostático, eletromagnético e térmico aplicável. |
| 4 | **Nome do Condutor (Duplo Clique)** | Texto | Duplo clique ou digitação livre | Duplo clique abre o catálogo de 538 cabos. Digitar um nome inexistente no catálogo ativa o modo manual limpo. |
| 5 | **Material** | — | `Alumínio 1350 (CA)`, `CAA (Alumínio/Aço)`, `Liga Al 6201 (CAL)`, `Liga Al 1120 (CAL)`, `Cobre`, `Aço Galvanizado`, `Alumoweld / OPGW` | Define $\alpha_{20}$ padrão, resistividade $\rho_{20}$, massa específica e constantes térmicas $K, \beta$ de curto-circuito. |
| 6 | **Instalação** | — | `Auto (pelo Y)`, `Aéreo`, `Diretamente Enterrado`, `Eletroduto Enterrado`, `Galeria Subterrânea` | `Auto (pelo Y)` assume `Aéreo` se $Y \ge 0$ e `Diretamente Enterrado` se $Y < 0$. Para eletroduto ou galeria, selecione explicitamente. |
| 7 | **X [m]** | `m` | Real (`-` / `+`) | Distância horizontal ao eixo central da estrutura ou vala (esquerda negativo, direita positivo). |
| 8 | **Y / Prof. [m]** | `m` | Real | **Convenção:** $Y \ge 0$ indica altura na torre/poste acima do solo; $Y < 0$ indica profundidade subterrânea abaixo do solo (ex.: `-0,95`). |
| 9 | **Flecha [m]** | `m` | Real (`>= 0`) | Flecha vertical no meio do vão para cabos aéreos. Editável em modo manual ou calculada automaticamente pela catenária. |
| 10 | **Tração [kgf]** | `kgf` | Real (`> 0`) | Tração horizontal de esticamento (EDS) usada quando o cálculo mecânico de flecha está marcado. |
| 11 | **N Subcond.** | Inteiro | `1, 2, 3, 4...` | Quantidade de subcondutores por fase no feixe. |
| 12 | **Esp. Feixe [m]** | `m` | Real (`>= 0`) | Espaçamento entre subcondutores adjacentes do feixe (ignorado quando `N Subcond. = 1`). |
| 13 | **Seção [mm²] (0=Auto)** | `mm²` | Real (`>= 0`) | Seção condutora efetiva usada no curto-circuito. Se deixada `0`, é estimada automaticamente por `Rcc20` e `Material`. |
| 14 | **D_cond [mm]** | `mm` | Real (`>= 0`) | Diâmetro externo metálico do condutor ($d_c$). Se `0`, estimado pela seção. |
| 15 | **D_ext [mm]** | `mm` | Real (`>= 0`) | Diâmetro externo total do cabo ($D_e$), incluindo cobertura ou isolação/capa. |
| 16 | **Rcc20 [Ω/km]** | `Ω/km` | Real (`>= 0`) | Resistência elétrica CC a $20\ ^\circ\text{C}$ por subcondutor. Se `0`, calculada por $\rho_{20}$ e `Seção`. |
| 17 | **Alpha20 [1/°C] (0=Auto)** | `1/°C` | Real (`>= 0`) | Coeficiente térmico de resistência a $20\ ^\circ\text{C}$. Atualizado ao trocar `Material`; se `0`, adota o padrão do metal. |
| 18 | **GMR [mm] (0=Auto)** | `mm` | Real (`>= 0`) | Raio Médio Geométrico individual. Se deixado `0`, é calculado analiticamente pela formação dos fios. |
| 19 | **Aterramento** | — | `Contínuo / 2 Pontas (Kron)`, `Seccionado / Ponto Único` | Define se guardas, mensageiros e blindagens sofrem Redução de Kron longitudinal em $Z$ ou operam abertos em uma extremidade ($I_g = 0$). |

---

## 3. Aba 2: Condições Ambientais, Ampacidade e Curto-Circuito

![Aba 2 - Condições Ambientais, Ampacidade e Curto-Circuito](../assets/screenshots/02_aba2_condicoes_ambientais_termicas.png)

### 3.1 Temperaturas de Projeto e Condições Climáticas

* **`Temp. Ambiente T_amb [°C]`:** temperatura do ar externo (aéreo) ou do solo na profundidade de instalação (enterrado). Define também a condição inicial fria no curto-circuito.
* **`Temp. Projeto Condutor T_op [°C]`:** temperatura total final de operação do condutor em regime permanente (ex.: `75 °C` para cabos nus, `90 °C` para XLPE/EPR, `105 °C` para HEPR, `150 °C` para CAA-TAL). A elevação térmica admissível resulta em $\Delta\theta = T_{\text{op}} - T_{\text{amb}}$ (portanto, `T_op` deve ser maior que `T_amb`).
* **`Temp. Ar Galeria Subt. [°C]`:** temperatura ambiente interna empregada apenas para cabos com `Instalação = Galeria Subterrânea`.
* **`Velocidade do Vento [m/s]` e `Ângulo do Vento [graus]`:** velocidade e incidência do vento para convecção forçada IEEE Std 738 em cabos nus (`90°` = vento transversal à linha; `0,0 m/s` = ar calmo).
* **`Radiação Solar H [W/m²]` e `Altitude da Linha [m]`:** intensidade solar global (`1000 W/m²` diurno padrão; `0` noturno) e altitude média para correção da densidade do ar.
* **`Pressão Vento Mec. [kgf/m²]` e `Espessura de Gelo [mm]`:** parâmetros mecânicos complementares do vão.

### 3.2 Parâmetros Térmicos ABNT NBR 11301 / IEC 60287 e Curto-Circuito

* **`Resistiv. Térm. Solo [K·m/W]`:** resistividade térmica do solo circundante (`0,9` solo úmido; `1,2` normal; `2,0` a `2,5` solo seco).
* **`Diâm. Int. Eletroduto [mm]`, `Diâm. Ext. Eletroduto [mm]` e `ρ Térm. Eletroduto [K·m/W]`:** dimensões e resistividade térmica da parede do duto (`3,5` PEAD; `6,0` PVC; `2,0` fibrocimento) quando `Instalação = Eletroduto Enterrado`.
* **`Fator Pelicular ks` e `Fator Proximidade kp`:** fatores construtivos da NBR 11301 (padrão `1,0`).
* **`Fixar Temp. da Blindagem [°C]`:** se desmarcado, adota $T_{\text{blind}} = T_{\text{amb}} + 0{,}75(T_{\text{op}} - T_{\text{amb}})$. Marque para informar valor fixo.
* **`Forçar Perdas Dielétricas Wd`:** inclui perdas dielétricas mesmo para tensões abaixo do limiar normativo de $U_0 = 127\ \text{kV}$.
* **`Sobrescrever T1, T3, T4, λ1`:** substitui o cálculo analítico pelos valores manuais informados nos 4 campos inferiores.
* **`Duração da Falta t_cc [s]`:** tempo de atuação da proteção para suportabilidade térmica de curto-circuito (ex.: `0,50` s).

---

## 4. Aba 3: Resultados Resumidos e Relatório de Engenharia

![Aba 3 - Resultados Resumidos e Relatório de Engenharia](../assets/screenshots/03_aba3_resultados_relatorio.png)

* **Quadro Resumo Superior (`wxGrid`):**
  * Exibe os parâmetros de cada circuito trifásico (`Z1` e `Z0` sem Kron e com Kron, `C1` e `C0` com Kron) e, para múltiplos circuitos, as linhas de acoplamento mútuo homopolar (`Mútua C1 <-> C2`).
  * A coluna **`Ampac. a T_op°C (Amb T_amb°C) [A]`** apresenta um único valor correspondente à corrente permanente para elevar o condutor de $T_{\text{amb}}$ até $T_{\text{op}}$.
  * As colunas **`Icc Cond. (T_amb / T_op °C) [kA]`** e **`Icc Blind. IEC60949`** exibem dois valores separados por `/`: o primeiro partindo da condição fria ($T_{\text{amb}} \to T_{\lim}$) e o segundo partindo da condição em carga ($T_{\text{op}} \to T_{\lim}$).
  * **Cópia com Cabeçalhos (`Ctrl+C` / `Ctrl+Shift+C`):** selecionar células ou clicar com o botão direito permite copiar os dados já acompanhados dos títulos das colunas em formato tabulado para colagem direta no Excel ou Bloco de Notas, ou exportar para `.csv`.
* **Memorial de Cálculo Completo:** relatório técnico dividido em 5 seções (Dados Gerais, Caracterização Individual/Térmica/Curto-Circuito de todos os condutores incluindo guardas, Parâmetros de Sequência e Quadripolos ABCD $\pi$-Nominal e Hiperbólico, Acoplamento Mútuo e Matrizes Completas de Fase $3\times 3$ ou $3M \times 3M$).

---

## 5. Barra Inferior de Ações Principais

* **`Calcular Parâmetros e Ampacidade`:** executa todo o cálculo e exibe a Aba 3.
* **`Catálogo de Cabos...`:** abre o gerenciador dos arquivos `.csv`.
* **`Exportar CSV Unificado...`:** exporta todos os condutores das 3 famílias em um único `.csv`.
* **`Copiar Relatório` / `Salvar Relatório...`:** copia para a área de transferência ou salva em arquivo `.txt` UTF-8.
* **`Sobre...` / `Sair`:** informações institucionais/licença GPLv3 e encerramento.

---

## 6. Catálogo Mestre de Condutores (Seleção, Edição e Cadastro CSV)

![Catálogo Mestre de Condutores](../assets/screenshots/04_catalogo_mestre_condutores.png)

* Permite filtrar instantaneamente os **538 condutores** distribuídos nos três arquivos da pasta `data/` (`condutores_nus_pararaios.csv`, `cabos_protegidos_compacta.csv` e `cabos_isolados_subterraneos.csv`) por `Família`, `Tipo` e parte do `Nome`.
* Para cadastrar um novo cabo no banco de dados permanente, clique em `Limpar p/ Novo Cadastro`, preencha os dados nas duas abas inferiores e clique em `Salvar / Atualizar no Banco de Dados CSV`. Caso o nome já exista, o sistema solicita confirmação antes de sobrescrever.
* Para ajustar parâmetros internos apenas para o projeto atual sem alterar o arquivo `.csv`, edite os campos desejados e clique diretamente em `OK (Selecionar Condutor)`.
* Caso os arquivos `.csv` sejam removidos acidentalmente do disco, o aplicativo inicia sem erros e recria automaticamente a pasta `data/` e os arquivos `.csv` quando um novo cabo for salvo.

---

## 7. Visualizador Gráfico 2D da Seção Transversal e Matriz de Distâncias

![Visualizador Gráfico 2D da Seção Transversal](../assets/screenshots/05_visualizador_geometria_2d.png)

* Diferencia visualmente cada circuito por cor (`Circuito 1` em azul, `Circuito 2` em vermelho, `Circuito 3` em verde, cabos guarda/mensageiros em cinza-escuro).
* **Círculos preenchidos** representam a posição física na torre, poste, vala ou galeria ($Y_{\text{ref}}$); **círculos vazados** indicam a posição no meio do vão com flecha ($Y_{\text{meio}}$).
* Dispõe de controle de tamanho de fonte (`6` a `22 pt`), zoom interativo pela roda do mouse, exportação de imagem em alta resolução (`Salvar PNG...`) e uma segunda aba contendo a tabela de coordenadas expandidas e a matriz simétrica de distâncias diretas $d_{ij}$ copiável para Excel.

---

## 8. Roteiros Operacionais Passo a Passo

### 8.1 Estudo de Linha Aérea Convencional
1. Na **Aba 1**, defina `Frequência`, `Tensão Base`, `Potência Base`, `Comprimento L` e `Resistiv. Solo`.
2. Configure 3 fases por circuito (`Circuito = 1`, `Fase A/B/C`, `Aéreo Nu / Guarda`) e dê duplo clique em `Nome do Condutor` para selecionar o cabo no catálogo (informando `N Subcond.` e `Esp. Feixe` caso haja feixe).
3. Adicione os cabos guarda com `Circuito = 0` e `Função = Guarda / Para-Raios` (ex.: `Steel 3/8" EHS` ou `OPGW`).
4. Informe `X [m]` e `Y [m] > 0`, defina `Flecha [m]` (ou marque o cálculo mecânico informando `Lvão` e `Tração`), confira em `Visualizar Geometria...`, ajuste `T_amb`, `T_op` e vento na **Aba 2**, e clique em **`Calcular Parâmetros e Ampacidade`**.

### 8.2 Estudo de Rede Compacta Protegida (Spacer Cable)
1. Configure 3 fases com família `Protegido (Rede Compacta)` (15 kV, 25 kV ou 34,5 kV) e 1 condutor com `Circuito = 0` e função `Mensageiro (Compacta)` nas cotas reais $X$ e $Y > 0$ do espaçador.
2. Na **Aba 2**, adote `T_op = 90,0 °C` e execute o cálculo.

### 8.3 Estudo de Alimentador ou Linha Subterrânea Blindada
1. Configure as 3 fases com família `Isolado Subterrâneo` e escolha o cabo XLPE, EPR ou HEPR desejado (não crie linhas separadas para a blindagem metálica: ela já integra cada fase subterrânea).
2. Informe **valores negativos** em `Y / Prof. [m]` (ex.: `-1,00` m), selecione explicitamente o meio em `Instalação` (`Diretamente Enterrado`, `Eletroduto Enterrado` ou `Galeria Subterrânea`) e defina o regime das blindagens em `Aterramento` (`Contínuo / 2 Pontas` ou `Seccionado / Ponto Único`).
3. Na **Aba 2**, confira `T_amb`, `T_op` (`90 °C` ou `105 °C`) e `Resistiv. Térm. Solo`, e clique em **`Calcular Parâmetros e Ampacidade`**.
