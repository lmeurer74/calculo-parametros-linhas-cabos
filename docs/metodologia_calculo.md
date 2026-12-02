# Metodologia e Fluxo Algorítmico de Cálculo

Este documento descreve a sequência computacional exata executada pelo motor numérico (`LineParameters::calculate`), as regras de inferência automática de parâmetros omitidos (`0 = Auto`) e a relação entre entradas primárias e grandezas derivadas.

* [Voltar ao README Principal](../README.md)

---

## 1. Pipeline Geral de Processamento

```mermaid
flowchart TD
    A["Entrada do Sistema (SystemInput)\nTopologia + Clima + Parâmetros Térmicos + Grade"] --> B["Etapa 1: Resolução Construtiva dos Condutores\n(Preenchimento analítico de campos 0=Auto)"]
    B --> C["Etapa 2: Geometria Transversal e Catenária\n(Meio de instalação, flecha e altura média h_média)"]
    C --> D["Etapa 3: Balanço Individual por Linha\n(Ampacidade IEEE 738 / NBR 11301 + Curto-Circuito IEC 60724/60949)"]
    C --> E["Etapa 4: Expansão em Condutores Primitivos\n(Subcondutores de feixe + Blindagens coaxiais subterrâneas)"]
    E --> F["Etapa 5: Montagem das Matrizes Primitivas\n[Z_prim] (Dubanton/Deri ou Carson SI) e [P_prim] (Maxwell)"]
    F --> G["Etapa 6: Condensação de Feixes em Grupos Lógicos\n(Fases A, B, C + Guardas, Mensageiros, Neutros e Blindagens)"]
    G --> H["Ramo A: Sem Redução de Kron\nExtrai submatriz de fases pura"]
    G --> I["Ramo B: Com Redução de Kron\nElimina grupos aterrados (Vg = 0)"]
    H --> J["Etapa 7: Fortescue, Transposição, Mútua Z0m/C0m e Quadripolos ABCD"]
    I --> J
    D --> K[" Consolidação (SystemCalculationResult)\nQuadro Resumo + Memorial Técnico Completo"]
    J --> K
```

---

## 2. Regra em Cascata para Campos Omitidos (`0 = Auto`)

Em catálogos comerciais ou estudos preliminares, é frequente a ausência de determinados parâmetros internos (como $\text{GMR}$ ou relação tubular $T/D$). O método `ConductorModel::resolveMissingParameters` aplica a seguinte hierarquia determinística antes de iniciar a montagem matricial:

| Ordem | Parâmetro Avaliado (`<= 0`) | Regra Física de Determinação Automática |
| :---: | :--- | :--- |
| 1 | **Coeficiente Térmico (`Alpha20`)** | Adota a constante normativa a $20\ ^\circ\text{C}$ associada ao `Material` selecionado (ex.: $0{,}00403$ para Al/CAA, $0{,}00393$ para Cobre). |
| 2 | **Seção Condutora (`conductingAreaMm2`)** | Se `Seção Total > 0`, iguala à seção total. Se `Rcc20 > 0`, calcula pela lei de Ohm $S = (\rho_{20} \cdot 1{,}02) / R_{cc20}$ (descontando automaticamente vazios de encordoamento e alma de aço). Apenas se `Rcc20 = 0`, estima pelo diâmetro $d_c$ e fator de ocupação ($0{,}75$ nu encordoado; $0{,}88$ compactado). |
| 3 | **Diâmetro do Condutor (`D_cond`)** | Se ausente e `Seção > 0`, estima $d_c = \sqrt{4 S / (\pi \cdot k_{\text{ocup}})}$. |
| 4 | **Resistência CC a 20 °C (`Rcc20`)** | Se ausente e `Seção > 0`, calcula $R_{cc20} = (\rho_{20} \cdot 1{,}02 / S) \cdot 1000\ [\Omega/\text{km}]$. |
| 5 | **Relação Tubular Pelicular (`Skin_TD`)** | Adota $0{,}50$ para condutores homogêneos maciços/encordoados e estima $0{,}5(1 - d_{\text{aço}}/d_c)$ (ou $0{,}35$) para cabos bimetálicos CAA/OPGW. |
| 6 | **Massa Linear (`weightKgPerM`)** | Se ausente (entrada manual), estima pela densidade específica do metal condutor somada à área anelar polimérica quando houver cobertura/isolação. |
| 7 | **Raio Médio Geométrico (`GMR`)** | Calcula analiticamente pelas coroas de fios (CAA), fator de compactação ($0{,}768 R$) ou relações exatas de encordoamento concêntrico ($7, 19, 37, 61\dots$ fios). |
| 8 | **Diâmetros de Camadas (`D_isol`, `D_ext`)** | Soma radialmente as espessuras de semicondutora interna, isolação, semicondutora externa, fios/fita de blindagem e capa externa. |

Toda inferência automática executada pelo motor é registrada em `result.technicalNotes` e impressa explicitamente na Seção 1 do Memorial de Cálculo para rastreabilidade de auditoria.

---

## 3. Tratamento Unificado de Topologias Mistas e Subterrâneas

1. **Ordenação Canônica de Grupos Lógicos:**
   Independentemente da ordem em que o usuário cadastre as linhas na grade visual, o motor ordena internamente os grupos de fases por `circuitId` crescente e, dentro de cada circuito, na sequência rigorosa `(Fase A, Fase B, Fase C)`, posicionando todos os condutores de retorno/proteção (`Guarda`, `Mensageiro`, `Neutro` e `Blindagens Subterrâneas`) nas linhas e colunas finais das matrizes primitivas. Isso assegura particionamento matricial exato na Redução de Kron e na transformação de Fortescue.

2. **Geração Implícita dos Condutores de Blindagem Subterrânea:**
   Para evitar erros de preenchimento pelo usuário em redes subterrâneas, cada linha configurada como `Isolado Subterrâneo` com blindagem ativa gera automaticamente dois elementos primitivos na mesma coordenada $(X, Y)$ do cabo:
   * Um elemento pertencente ao grupo lógico da **Fase** (com $R_{ca}$ e $\text{GMR}$ da veia central);
   * Um elemento pertencente a um grupo lógico dedicado de **Blindagem** (`Blind_A1`, `Blind_B1`, etc., com $R_{\text{blind}}$, $\text{GMR}_{\text{blind}}$ e raio de acoplamento mútuo interno $R_b$).

3. **Distinção entre Aterramento em Ambas as Extremidades vs. Ponto Único:**
   * Na matriz de impedância $[Z]$, somente os condutores marcados como `Contínuo / 2 Pontas (Kron)` possuem caminho fechado para circulação de corrente longitudinal induzida ($V_g = 0, I_g \ne 0$) e entram na eliminação de Kron.
   * Condutores marcados como `Seccionado / Ponto Único` permanecem com corrente longitudinal nula ($I_g = 0$), sendo omitidos da redução de $[Z]$ e tendo $\lambda_1 = 0$ no cálculo térmico.

---

## 4. Especificação de Entradas Primárias e Grandezas Derivadas

### 4.1 Variáveis Primárias de Entrada
* **Sistema e Clima:** $f$, $V_{\text{base}}$, $S_{\text{base}}$, $L$, $L_{\text{vão}}$, $\rho_{\text{terra}}$, $T_{\text{amb}}$, $T_{\text{op}}$, $T_{\text{galeria}}$, $v_{\text{vento}}$, $\phi_{\text{vento}}$, $H_{\text{solar}}$, altitude, $\rho_{\text{térm,solo}}$, dimensões do eletroduto e duração de falta $t_{cc}$.
* **Por Linha da Grade:** circuito, função elétrica, família construtiva, material, meio de instalação, coordenadas $(X, Y)$, flecha/tração, parâmetros do feixe $(N, S)$ e parâmetros elétricos/dimensionais do cabo.

### 4.2 Grandezas Derivadas Produzidas pelo Motor
* **Geometria Efetiva:** flecha catenária $d_{\text{flecha}}$, cota de meio de vão $Y_{\text{meio}}$, altura média equivalente $h_{\text{média}}$, coordenadas individuais expandidas de todos os subcondutores e matriz simétrica de distâncias diretas $d_{ij}$.
* **Parâmetros Individuais:** $R_{cc}(T_{\text{op}})$, fatores $y_s$ e $y_p$, $R_{ca}(T_{\text{op}})$, reatância interna $X_{\text{int}}$, impedância própria de laço com o solo $Z_{ii}$, resistência e GMR equivalentes da blindagem subterrânea.
* **Desempenho Térmico e Curto-Circuito:** parcelas térmicas ($q_{\text{conv}}, q_{\text{rad}}, q_{\text{sol}}$ ou $T_1, T_3, T_4, \lambda_1, W_d$), ampacidade contínua $I_{\text{adm}}$ e correntes suportáveis de curto-circuito do condutor e da blindagem (adiabática IEC 60724 e não-adiabática IEC 60949 em $T_{\text{amb}}$ e $T_{\text{op}}$).
* **Matrizes e Sequências:** matrizes reduzidas $[Z_{abc}]$, $[C_{abc}]$ e $[Y_{abc}]$, componentes de sequência positiva e zero ($Z_1, C_1, Y_1, Z_0, C_0, Y_0$) em unidades físicas e em $\text{pu}$ (antes e após Kron), acoplamentos mútuos homopolares ($Z_{0m}, C_{0m}, Y_{0m}$) e constantes complexas $Z_c, \text{SIL}, \gamma, A, B, C, D$.
