# Fundamentação Teórica e Modelagem Física

Este documento apresenta a formulação matemática, eletromagnética, eletrostática, térmica e termomecânica implementada no motor numérico da aplicação.

* [Voltar ao README Principal](../README.md)

---

## Sumário

1. [Topologia Estrutural, Geometria de Feixes e Efeito da Flecha](#1-topologia-estrutural-geometria-de-feixes-e-efeito-da-flecha)
2. [Física dos Condutores Metálicos, GMR Analítico e Efeito Pelicular](#2-física-dos-condutores-metálicos-gmr-analítico-e-efeito-pelicular)
3. [Impedância Longitudinal com Retorno pelo Solo (Carson e Dubanton/Deri)](#3-impedância-longitudinal-com-retorno-pelo-solo-carson-e-dubantonderi)
4. [Modelagem Eletromagnética de Condutores Semi-Isolados (Rede Compacta) e Cabos Isolados Subterrâneos](#4-modelagem-eletromagnética-de-condutores-semi-isolados-rede-compacta-e-cabos-isolados-subterrâneos)
5. [Potenciais Eletrostáticos de Maxwell e Capacitâncias nos Três Regimes](#5-potenciais-eletrostáticos-de-maxwell-e-capacitâncias-nos-três-regimes)
6. [Redução Matricial de Feixes e Redução Analítica de Kron](#6-redução-matricial-de-feixes-e-redução-analítica-de-kron)
7. [Componentes Simétricas, Acoplamento Mútuo e Quadripolos ABCD](#7-componentes-simétricas-acoplamento-mútuo-e-quadripolos-abcd)
8. [Ampacidade Térmica em Regime Permanente (IEEE 738 e ABNT NBR 11301)](#8-ampacidade-térmica-em-regime-permanente-ieee-738-e-abnt-nbr-11301)
9. [Suportabilidade Térmica de Curto-Circuito (IEC 60724 e IEC 60949)](#9-suportabilidade-térmica-de-curto-circuito-iec-60724-e-iec-60949)

---

## 1. Topologia Estrutural, Geometria de Feixes e Efeito da Flecha

### 1.1 Expansão Geométrica de Feixes de Subcondutores (Bundles)

Em linhas de transmissão com múltiplos subcondutores por fase conectados por espaçadores, cada fase é definida pela coordenada do seu centro geométrico $(X_{\text{fase}}, Y_{\text{fase}})$, pelo número de subcondutores ($N$), pelo espaçamento entre subcondutores adjacentes ($S$) e pelo ângulo de rotação ($\alpha$). As coordenadas individuais $(x_k, y_k)$ de cada subcondutor $k \in \{0, \dots, N-1\}$ são determinadas analiticamente:

1. **Condutor Simples ($N = 1$):**
   $$(x_0, y_0) = (X_{\text{fase}}, Y_{\text{fase}})$$

2. **Feixe Duplo ($N = 2$):**
   $$x_k = X_{\text{fase}} \pm \frac{S}{2} \cos\alpha, \quad y_k = Y_{\text{fase}} \pm \frac{S}{2} \sin\alpha$$

3. **Feixe Triangular Equilátero ($N = 3$):** vértices inscritos em circunferência de raio $A = \frac{S}{\sqrt{3}}$:
   $$x_k = X_{\text{fase}} + A \cos\left(\alpha + \frac{2\pi k}{3}\right), \quad y_k = Y_{\text{fase}} + A \sin\left(\alpha + \frac{2\pi k}{3}\right)$$

4. **Feixe Quadrado Regular ($N = 4$):** vértices inscritos em circunferência de raio $A = \frac{S}{\sqrt{2}}$:
   $$x_k = X_{\text{fase}} + A \cos\left(\alpha + \frac{\pi}{4} + \frac{k\pi}{2}\right), \quad y_k = Y_{\text{fase}} + A \sin\left(\alpha + \frac{\pi}{4} + \frac{k\pi}{2}\right)$$

5. **Feixe Poligonal Circular Regular ($N \ge 5$):** subcondutores distribuídos sobre raio $A = \frac{S}{2 \sin(\pi / N)}$:
   $$x_k = X_{\text{fase}} + A \cos\left(\alpha + \frac{2\pi k}{N}\right), \quad y_k = Y_{\text{fase}} + A \sin\left(\alpha + \frac{2\pi k}{N}\right)$$

![Geometrias de Feixes de Condutores](../assets/diagrams/bundle_geometries.png)

### 1.2 Catenária do Vão e Altura Média Equivalente

Ao longo de um vão aéreo de comprimento $L_{\text{vão}}$, o condutor assume perfil catenário sob ação do peso próprio e carregamentos climáticos. Nos modelos eletromagnéticos bidimensionais de parâmetros distribuídos (padrão EMTP — H. W. Dommel), substitui-se a altura variável ao longo do vão por um condutor horizontal equivalente situado na **altura média equivalente** ($h_{\text{média}}$):

$$h_{\text{média}} = y_{\text{meio}} + \frac{y_{\text{torre}} - y_{\text{meio}}}{3} = \frac{2 \cdot y_{\text{meio}} + y_{\text{torre}}}{3} = y_{\text{torre}} - \frac{2}{3} d_{\text{flecha}}$$

Quando o cálculo mecânico automático é habilitado pelo usuário, a flecha vertical parabólica $d_{\text{flecha}}$ é determinada a partir da massa linear do cabo ($w_c$), eventual espessura radial de gelo ($t_{\text{gelo}}$ com $\rho_{\text{gelo}} = 915\ \text{kg/m}^3$) e tração horizontal de projeto ($T_{\text{tração}}$):

$$w_i = \pi \cdot t_{\text{gelo}} \cdot (D_{\text{ext}} + t_{\text{gelo}}) \cdot \rho_{\text{gelo}}, \quad w_{\text{vert}} = w_c + w_i$$

$$d_{\text{flecha}} = \frac{w_{\text{vert}} \cdot L_{\text{vão}}^2}{8 \cdot T_{\text{tração}}} \implies y_{\text{meio}} = y_{\text{torre}} - d_{\text{flecha}}$$

![Geometria da Torre e Altura Média Equivalente](../assets/diagrams/tower_geometry_and_sag.png)

Para instalações subterrâneas ($Y < 0$), não há flecha catenária ($d_{\text{flecha}} = 0$) e a cota $|Y|$ representa diretamente a profundidade do centro do cabo abaixo da superfície do solo.

---

## 2. Física dos Condutores Metálicos, GMR Analítico e Efeito Pelicular

### 2.1 Correção Térmica da Resistência em Corrente Contínua

Partindo da resistência elétrica em corrente contínua a $20\ ^\circ\text{C}$ ($R_{cc20}$, em $\Omega/\text{km}$), a resistência na temperatura de operação $T_{\text{op}}$ é obtida por:

$$R_{cc}(T_{\text{op}}) = R_{cc20} \cdot \bigl[1 + \alpha_{20} \cdot (T_{\text{op}} - 20)\bigr]$$

onde $\alpha_{20}$ é o coeficiente de variação térmica da resistência a $20\ ^\circ\text{C}$ ($\text{Alumínio 1350} = 0{,}00403\ ^\circ\text{C}^{-1}$; $\text{Liga Al 1120} = 0{,}00390\ ^\circ\text{C}^{-1}$; $\text{Cobre} = 0{,}00393\ ^\circ\text{C}^{-1}$; $\text{Liga Al 6201} = 0{,}00347\ ^\circ\text{C}^{-1}$; $\text{Alumoweld/OPGW} = 0{,}00360\ ^\circ\text{C}^{-1}$; $\text{Aço Galvanizado} = 0{,}00450\ ^\circ\text{C}^{-1}$).

### 2.2 Efeitos Pelicular ($y_s$) e de Proximidade ($y_p$)

Conforme a **ABNT NBR 11301 / IEC 60287-1-1**, a resistência efetiva em corrente alternada na frequência $f$ é dada por:

$$R_{ca}(T_{\text{op}}) = R_{cc}(T_{\text{op}}) \cdot (1 + y_s + y_p)$$

Para condutores tubulares ou compostos com núcleo não condutor/ferromagnético (como cabos CAA e OPGW, caracterizados pela razão espessura/diâmetro $T/D < 0{,}5$), o fator $k_s$ recebe correção geométrica em função da razão interna/externa $q = 1 - 2(T/D)$:

$$k_{s,\text{ef}} = k_s \cdot \frac{(1 - q)(1 + 2q)^2}{(1 + q)^3}, \quad x_s^2 = \frac{8 \pi f k_{s,\text{ef}} \cdot 10^{-7}}{R'_{cc}(T_{\text{op}})}$$

onde $R'_{cc}(T_{\text{op}})$ está em $\Omega/\text{m}$. O fator pelicular $y_s$ é avaliado por aproximação polinomial contínua por partes:

$$y_s = \begin{cases}
\dfrac{x_s^4}{192 + 0{,}8 x_s^4}, & 0 < x_s \le 2{,}8 \\[8pt]
-0{,}136 - 0{,}0177 x_s + 0{,}0563 x_s^2, & 2{,}8 < x_s \le 3{,}8 \\[6pt]
0{,}354 x_s - 0{,}733, & x_s > 3{,}8
\end{cases}$$

Para cabos próximos (especialmente subterrâneos com espaçamento entre eixos $s$ comparável ao diâmetro condutor $d_c$), contabiliza-se adicionalmente o efeito de proximidade $y_p$:

$$x_p^2 = \frac{8 \pi f k_p \cdot 10^{-7}}{R'_{cc}(T_{\text{op}})}, \quad f(x_p) = \frac{x_p^4}{192 + 0{,}8 x_p^4}, \quad y_p = f(x_p) \left(\frac{d_c}{s}\right)^2 \left[0{,}312 \left(\frac{d_c}{s}\right)^2 + \frac{1{,}18}{f(x_p) + 0{,}27}\right]$$

### 2.3 Determinação Analítica do GMR e Reatância Interna

Quando o Raio Médio Geométrico ($\text{GMR}$) não consta no catálogo ($0 = \text{Auto}$), o sistema o deduz pela geometria interna do encordoamento de raio externo $R = d_c / 2$:
* **Condutores compactados (Classe 2 — NBR NM 280):** $\text{GMR} = 0{,}7680 \cdot R$.
* **Condutor sólido cilíndrico ($m = 1$):** $\text{GMR} = e^{-1/4} R = 0{,}7788 \cdot R$.
* **Encordoamentos concêntricos homogêneos ($m = 3, 7, 19, 37, 61, \dots$):** utiliza os fatores analíticos exatos do produto das $m^2$ distâncias entre fios ($0{,}6778 R$ para 3 fios; $0{,}7257 R$ para 7 fios; $0{,}7577 R$ para 19 fios; $0{,}7678 R$ para 37 fios; $0{,}7722 R$ para 61 fios).
* **Cabos bimetálicos CAA (ACSR):** reconstrói explicitamente as coordenadas $(x_w, y_w)$ dos $m$ fios de alumínio nas coroas externas e calcula a média geométrica das $m^2$ distâncias mútuas e próprias:
  $$\text{GMR} = \exp\left(\frac{1}{m^2} \sum_{u=1}^m \sum_{v=1}^m \ln d_{uv}\right), \quad d_{uu} = 0{,}7788 \cdot r_{\text{fio}}$$

A parcela de reatância indutiva interna do condutor resulta em:

$$X_{\text{int}} = \omega \frac{\mu_0}{2\pi} \ln\left(\frac{R}{\text{GMR}}\right) \cdot 1000 \quad [\Omega/\text{km}]$$

---

## 3. Impedância Longitudinal com Retorno pelo Solo (Carson e Dubanton/Deri)

Considere dois condutores elementares paralelos $i$ e $k$ situados nas coordenadas transversais $(x_i, y_i)$ e $(x_k, y_k)$ em meio com solo homogêneo de resistividade $\rho_{\text{terra}}$ ($\Omega\cdot\text{m}$). Seja $d_{ik} = \sqrt{(x_i - x_k)^2 + (y_i - y_k)^2}$ a distância direta entre eles. O software disponibiliza duas formulações clássicas:

### 3.1 Método da Profundidade Complexa de Dubanton / Deri / Gary (Padrão EMTP)

Substitui o solo condutor por um plano de retorno superconductor situado à profundidade complexa $p$ abaixo da superfície do solo:

$$p = \sqrt{\frac{\rho_{\text{terra}}}{j \omega \mu_0}} \quad [\text{m}]$$

Os elementos próprios e mútuos da matriz primitiva de impedância longitudinal (em $\Omega/\text{m}$, multiplicados por $1000$ para $\Omega/\text{km}$) são dados por:

$$Z_{ii} = R'_{ca,i} + j \omega \frac{\mu_0}{2\pi} \ln\left(\frac{2(|y_i| + p)}{\text{GMR}_i}\right)$$

$$Z_{ik} = j \omega \frac{\mu_0}{2\pi} \ln\left(\frac{\sqrt{(x_i - x_k)^2 + (|y_i| + |y_k| + 2p)^2}}{d_{ik}}\right)$$

Esta formulação fechada preserva elevada precisão tanto em frequência fundamental ($50/60\ \text{Hz}$) quanto em frequências mais altas, funcionando de forma contínua para condutores aéreos e subterrâneos.

### 3.2 Equações Modificadas de Carson no Sistema Internacional (W. H. Kersting)

Adotando os primeiros termos da série de Carson em frequência industrial, define-se a resistência equivalente da terra $\Delta R$ e a profundidade equivalente de retorno de Carson $D_e$:

$$\Delta R = \pi^2 f \cdot 10^{-4} \quad [\Omega/\text{km}], \qquad D_e = 658{,}87 \sqrt{\frac{\rho_{\text{terra}}}{f}} \quad [\text{m}]$$

Resultando nas equações explícitas em $\Omega/\text{km}$:

$$Z_{ii} = \bigl(R_{ca,i} + \Delta R\bigr) + j \left(\omega \frac{\mu_0}{2\pi} \cdot 1000\right) \ln\left(\frac{D_e}{\text{GMR}_i}\right)$$

$$Z_{ik} = \Delta R + j \left(\omega \frac{\mu_0}{2\pi} \cdot 1000\right) \ln\left(\frac{D_e}{d_{ik}}\right)$$

---

## 4. Modelagem Eletromagnética de Condutores Semi-Isolados (Rede Compacta) e Cabos Isolados Subterrâneos

A aplicação modela de forma distinta as três famílias construtivas de cabos empregadas em Sistemas Elétricos de Potência, respeitando as diferenças físicas de confinamento de campo magnético e elétrico:

| Característica Física | Cabo Aéreo Nu / Guarda / OPGW | Condutor Semi-Isolado / Protegido (Rede Compacta) | Cabo Isolado Subterrâneo Blindado |
| :--- | :--- | :--- | :--- |
| **Normas de Referência** | ABNT NBR 7270, 7271, 16686, 14074 | ABNT NBR 11873 (15 kV, 25 kV, 34,5 kV) | ABNT NBR 7286, 7287 / IEC 60840, 62067 |
| **Camada Dielétrica** | Inexistente (ar atmosférico) | Cobertura protetora em XLPE resistente ao trilhamento (sem isolamento pleno) | Isolação plena extrudada (XLPE 90 °C, EPR 90 °C ou HEPR 105 °C) + semicondutoras |
| **Blindagem Metálica** | Inexistente (cabos guarda externos na torre) | Inexistente sobre as fases; utiliza cabo mensageiro nu aterrado | Concêntrica individual por fase (coroa de fios ou fita metálica helicoidal) |
| **Campo Elétrico CA** | Não confinado (acoplamento mútuo no ar) | **Não confinado** (divide-se entre a cobertura polimérica e o ar externo) | **100% confinado** entre a veia central e a blindagem metálica aterrada ($V_s = 0$) |
| **Campo Magnético CA** | Não confinado (retorno pelo solo e cabos guarda) | Não confinado (espaçamento reduzido em espaçador losangular reduz $X_1$) | Acoplado coaxialmente com a blindagem metálica e pelo solo circundante |
| **Ordem da Matriz Primitiva (1 Circuito)** | $3 \times 3$ (sem guarda) a $5 \times 5$ (2 guardas) | $4 \times 4$ (3 fases protegidas + 1 mensageiro) | $6 \times 6$ (3 veias + 3 blindagens) ou $7 \times 7$ (com neutro adicional) |
| **Modelo de Ampacidade** | IEEE Std 738 / ABNT NBR 5422 | ABNT NBR 11301 / IEC 60287 ao ar livre com radiação solar | ABNT NBR 11301 / IEC 60287 (solo com Kennelly, eletroduto ou galeria) |

### 4.1 Condutores Semi-Isolados / Cobertos — Redes Aéreas Compactas (*Spacer Cable* — ABNT NBR 11873)

Os cabos protegidos de média tensão (frequentemente denominados **condutores cobertos ou semi-isolados**) são constituídos por um núcleo metálico compactado Classe 2 (alumínio 1350, liga 6201 ou cobre, com $\text{GMR}_c = 0{,}7680 \cdot r_c$), eventual camada semicondutora interna de equalização (nas classes de 25 kV e 34,5 kV) e cobertura polimérica extrudada em XLPE resistente ao intemperismo e ao trilhamento elétrico superficial de espessura $t_{\text{cob}}$, totalizando o diâmetro externo:

$$D_{\text{ext}} = d_c + 2 \, t_{\text{cob}}$$

Diferentemente dos cabos subterrâneos, **não há blindagem metálica sobre a cobertura**: a camada polimérica destina-se a suportar toques transitórios de arborização e reduzir o espaçamento entre fases, mas a superfície externa do polímero não está ao potencial de terra. As três fases são sustentadas ao longo do vão por espaçadores poliméricos losangulares presos a um **cabo mensageiro de aço ou Alumoweld multiaterrado**, formando um sistema acoplado de 4 condutores ($3\text{ fases} + 1\text{ mensageiro}$):

1. **Comportamento Magnético e Reatância Série:** como os polímeros e o ar possuem permeabilidade magnética $\mu \approx \mu_0$, a cobertura não altera o enlace de fluxo magnético. As impedâncias próprias e mútuas da matriz primitiva $4 \times 4$ são calculadas por Carson ou Dubanton/Deri utilizando o $\text{GMR}_c$ metálico e as coordenadas reais do espaçador. Em razão da proximidade geométrica entre fases ($15\ \text{cm}$ a $35\ \text{cm}$ contra $0{,}8\ \text{m}$ a $2{,}0\ \text{m}$ em redes convencionais nuas), o termo $\ln(D_e / d_{ik})$ cresce nas mútuas e reduz a reatância indutiva de sequência positiva $X_1$ em cerca de $30\%$ a $50\%$, melhorando a regulação de tensão do alimentador.
2. **Eliminação do Cabo Mensageiro:** quando o cabo mensageiro é continuamente aterrado (`Contínuo / 2 Pontas`), sua linha e coluna na matriz $4 \times 4$ sofrem Redução de Kron tanto em $[Z]$ quanto em $[P]$, alterando significativamente a impedância homopolar $Z_0$.

### 4.2 Cabos Isolados Subterrâneos Blindados (ABNT NBR 7286 / 7287 e IEC 60840 / 62067)

Um cabo de potência isolado unipolar de média ou alta tensão apresenta construção concêntrica multicamada composta sequencialmente por:
1. **Veia condutora central compactada** de diâmetro $d_c$ ($r_c = d_c / 2$) e $\text{GMR}_c = 0{,}7680 \, r_c$;
2. **Blindagem semicondutora interna** de espessura $t_{\text{semi,int}}$ (elimina vazios de ar sobre os fios e uniformiza o campo elétrico radial);
3. **Isolação plena** em XLPE ($90\ ^\circ\text{C}$), EPR ($90\ ^\circ\text{C}$) ou HEPR ($105\ ^\circ\text{C}$) de espessura $t_{\text{isol}}$;
4. **Blindagem semicondutora externa** de espessura $t_{\text{semi,ext}}$, definindo o diâmetro sobre o conjunto isolante:
   $$D_i = d_c + 2 \bigl(t_{\text{semi,int}} + t_{\text{isol}} + t_{\text{semi,ext}}\bigr)$$
5. **Blindagem metálica concêntrica** (fios helicoidais ou fita metálica sobreposta), responsável por confinar o campo elétrico, drenar correntes capacitivas e conduzir correntes de falta fase-terra;
6. **Capa polimérica externa** (PVC, PE ou XLPE) de espessura $t_{\text{capa}}$, resultando no diâmetro externo global $D_e$:
   $$D_e = D_i + 2 \bigl(\delta_{\text{blind}} + t_{\text{capa}}\bigr)$$

#### Temperatura Operacional e Parâmetros Equivalentes da Blindagem Metálica

Quando não fixada manualmente pelo usuário, a temperatura média de operação da blindagem metálica em regime permanente reflete a queda térmica através da isolação principal (ABNT NBR 11301):

$$T_{\text{blind}} = T_{\text{amb}} + 0{,}75 \cdot \bigl(T_{\text{op}} - T_{\text{amb}}\bigr)$$

A resistividade do metal da blindagem é corrigida para $T_{\text{blind}}$ via $\rho_s(T_{\text{blind}}) = \rho_{s20}[1 + \alpha_{s20}(T_{\text{blind}} - 20)]$, distinguindo-se dois arranjos construtivos:

1. **Blindagem a Fios Concêntricos ($k$ fios helicoidais de diâmetro $d_s$):**
   * Raio médio da coroa de fios (distância geométrica mútua coaxial $d_{c,s}$ entre a veia central e sua própria blindagem):
     $$R_b = \frac{D_i + d_s}{2}$$
   * Raio Médio Geométrico equivalente da coroa circular de $k$ fios individuais ($\text{GMR}_{\text{fio}} = 0{,}7788 \, d_s / 2$):
     $$\text{GMR}_{cn} = \left(k \cdot \text{GMR}_{\text{fio}} \cdot R_b^{k-1}\right)^{1/k} = R_b \cdot \left(\frac{k \cdot 0{,}7788 (d_s/2)}{R_b}\right)^{1/k}$$
   * Resistência longitudinal equivalente dos $k$ fios em paralelo (incluindo fator de encordoamento helicoidal $1{,}02$):
     $$R_{\text{blind}} = \frac{1}{k} \cdot \frac{\rho_s(T_{\text{blind}}) \cdot 1{,}02}{\pi (d_s/2)^2} \cdot 1000 \quad [\Omega/\text{km}]$$

2. **Blindagem em Fita Metálica Helicoidal (espessura $T$ e sobreposição percentual $z_{\%}$, em $\text{mm}$):**
   * Diâmetro externo sobre a fita $d_{s,\text{ext}} = D_i + 2T$ e raio médio geométrico da casca cilíndrica tubular fina:
     $$\text{GMR}_{\text{fita}} = R_b = \frac{d_{s,\text{ext}} - T}{2}$$
   * Resistência longitudinal equivalente no Sistema Internacional (formulação de W. H. Kersting convertida ao SI com fator de sobreposição):
     $$R_{\text{blind}} = \frac{4{,}2635 \times 10^8 \cdot \rho_s(T_{\text{blind}})}{d_{s,\text{ext}} \cdot T} \cdot \left(\frac{1{,}15}{1 + z_{\%}/100}\right) \quad [\Omega/\text{km}]$$

#### Montagem da Matriz Primitiva $2N \times 2N$ de Cabos Subterrâneos

Cada fase subterrânea blindada gera **dois condutores elementares** na matriz primitiva de impedâncias: a veia central ($c_i$) e sua blindagem ($s_i$), posicionados no mesmo eixo $(x_i, y_i)$ na vala, banco de dutos ou galeria ($y_i < 0$). Para um circuito trifásico simples ($3\text{ veias} + 3\text{ blindagens}$), a matriz primitiva $6 \times 6$ é particionada em quatro submatrizes $3 \times 3$:

$$\begin{bmatrix} [V_c] \\ [V_s] \end{bmatrix} = \begin{bmatrix} [Z_{cc}] & [Z_{cs}] \\ [Z_{sc}] & [Z_{ss}] \end{bmatrix} \begin{bmatrix} [I_c] \\ [I_s] \end{bmatrix}$$

As distâncias geométricas $d_{ik}$ introduzidas nas equações de Dubanton/Deri ou Carson obedecem a três casos distintos:
* **Impedância própria da veia ($Z_{c_i, c_i}$) e da blindagem ($Z_{s_i, s_i}$):** empregam respectivamente $\text{GMR}_{c,i}$ com $R_{ca,i}(T_{\text{op}})$ e $\text{GMR}_{\text{blind},i}$ com $R_{\text{blind},i}(T_{\text{blind}})$.
* **Impedância mútua entre a veia $c_i$ e sua própria blindagem coaxial $s_i$ ($Z_{c_i, s_i}$):** como são concêntricos, o enlace magnético externo a $R_b$ é idêntico para ambos, adotando-se a distância média geométrica entre o cilindro interno e a casca envolvente $d_{c_i, s_i} = R_{b,i}$.
* **Impedância mútua entre condutores pertencentes a cabos distintos ($i \ne k$, seja veia-veia, veia-blindagem vizinha ou blindagem-blindagem):** utiliza a distância euclidiana entre os centros dos dois cabos $D_{ik} = \sqrt{(x_i - x_k)^2 + (y_i - y_k)^2}$, pois pelo teorema da distância média geométrica a distância média entre um ponto externo e uma circunferência coincide com a distância ao centro da circunferência.

---

## 5. Potenciais Eletrostáticos de Maxwell e Capacitâncias nos Três Regimes

### 5.1 Condutores Aéreos Nus e Condutores Semi-Isolados (Rede Compacta)

Considerando o plano do solo ($y = 0$) como superfície equipotencial de potencial nulo ($V = 0$), os coeficientes de potencial de Maxwell (em $\text{m/F}$) entre condutores aéreos situados às alturas médias $h_i, h_k$ e distância à imagem espelhada $D_{ik} = \sqrt{(x_i - x_k)^2 + (h_i + h_k)^2}$ são:

$$P_{ii} = \frac{1}{2\pi \varepsilon_0} \ln\left(\frac{2 h_i}{r_{\text{ext},i}}\right), \qquad P_{ik} = \frac{1}{2\pi \varepsilon_0} \ln\left(\frac{D_{ik}}{d_{ik}}\right)$$

* **Em condutores aéreos nus:** $r_{\text{ext},i} = d_{c,i} / 2$.
* **Em condutores semi-isolados de Rede Compacta (ABNT NBR 11873):** como não existe blindagem metálica aterrada sobre a cobertura polimérica, o campo elétrico atravessa o polímero e fecha suas linhas de fluxo pelo ar externo até o cabo mensageiro aterrado, as fases adjacentes no espaçador e o solo. No modelo eletrostático de potenciais externos implementado em `LineParameters`, o contorno externo do cabo coberto é representado com $r_{\text{ext},i} = D_{\text{ext},i} / 2$ (e na formulação analítica composta do dielétrico misto polimérico + ar soma-se a queda radial interna $\frac{1}{2\pi\varepsilon_0\varepsilon_r}\ln(r_{\text{ext},i}/r_{c,i})$, cuja contribuição frente ao termo dominante no ar $\ln(2h_i/r_{\text{ext},i})$ é da ordem de $1\%$ a $2\%$). Devido à forte proximidade entre as fases e o mensageiro no espaçador losangular, a capacitância de sequência positiva $C_1$ de uma rede compacta eleva-se tipicamente para $13$ a $18\ \text{nF/km}$ (frente a $8$ a $10\ \text{nF/km}$ em linhas aéreas convencionais).

Após condensação algébrica de eventuais feixes e eliminação de Kron dos cabos guarda e mensageiros ($V_g = 0$), a matriz de capacitâncias nodais de fase e a matriz de admitância shunt resultam em:

$$[C_{abc}] = [P_{\text{reduzido}}]^{-1}, \qquad [Y_{abc}] = j \omega [C_{abc}]$$

### 5.2 Cabos Isolados Subterrâneos Blindados (Confinamento Eletrostático Coaxial)

Em cabos isolados dotados de blindagem metálica (semicondutora externa + fita ou fios concêntricos) referenciada à terra ($V_{\text{blind}} = 0$), todas as linhas de campo elétrico originadas na veia energizada encerram-se integralmente na superfície interna da blindagem. Consequentemente:
1. **Inexiste acoplamento capacitivo mútuo entre fases distintas:** $C_{ab} = C_{bc} = C_{ca} = 0$, tornando a matriz $[C_{abc}]$ estritamente diagonal;
2. **As capacitâncias de sequência positiva, negativa e zero são rigorosamente iguais:** $C_1 = C_2 = C_0 = C_{\text{coaxial}}$;
3. **Elevada susceptância capacitiva:** devido à pequena espessura $t_{\text{isol}}$ e à permissividade $\varepsilon_r$ do XLPE ($\approx 2{,}3$ a $2{,}5$) ou EPR/HEPR ($\approx 2{,}8$ a $3{,}5$), a capacitância atinge $150$ a $600\ \text{nF/km}$ ($20$ a $50$ vezes superior à de linhas aéreas), gerando expressiva corrente capacitiva de carregamento ($I_{\text{chg}} = \omega C_1 V_{fn} L$).

O programa calcula $C_0$ conforme a geometria da blindagem metálica:
* **Para blindagem em fita metálica (cilindros coaxiais contínuos de raios $r_c = d_c/2$ e $R_{\text{isol}} = D_i/2$):**
  $$C_0 = \frac{2\pi \varepsilon_0 \varepsilon_r}{\ln(R_{\text{isol}} / r_c)} \quad [\text{F/m}]$$

* **Para neutro/blindagem a fios concêntricos ($k$ fios de raio $r_{\text{fio}} = d_s/2$ distribuídos sobre o círculo $R_b = (D_i + d_s)/2$):**
  $$C_0 = \frac{2\pi \varepsilon_0 \varepsilon_r}{\ln(R_b / r_c) - \dfrac{1}{k} \ln\left(\dfrac{k \cdot r_{\text{fio}}}{R_b}\right)} \quad [\text{F/m}]$$

---

## 6. Redução Matricial de Feixes e Redução Analítica de Kron

### 6.1 Agrupamento de Feixes de Subcondutores

Os subcondutores pertencentes a um mesmo feixe compartilham a mesma queda de tensão longitudinal por unidade de comprimento e dividem a corrente da fase. A condensação da matriz primitiva elementar para grupos lógicos é obtida pela média dupla sobre os subcondutores dos grupos $p$ e $q$:

$$Z_{\text{grupo}}(p, q) = \frac{1}{N_p N_q} \sum_{i \in p} \sum_{j \in q} Z_{\text{elem}}(i, j), \qquad P_{\text{grupo}}(p, q) = \frac{1}{N_p N_q} \sum_{i \in p} \sum_{j \in q} P_{\text{elem}}(i, j)$$

### 6.2 Redução de Kron dos Condutores Aterrados (Para-Raios, Mensageiros e Blindagens Subterrâneas)

Particionando o sistema linear entre os condutores de fase energizados ($w$) e todos os condutores aterrados continuamente em ambas as extremidades ($g$: cabos para-raios/OPGW em linhas nuas, cabo mensageiro em redes compactas e as $3$ blindagens metálicas em cabos subterrâneos, onde $V_g = 0$):

$$\begin{bmatrix} [V_w] \\ [0] \end{bmatrix} = \begin{bmatrix} [Z_{ww}] & [Z_{wg}] \\ [Z_{gw}] & [Z_{gg}] \end{bmatrix} \begin{bmatrix} [I_w] \\ [I_g] \end{bmatrix} \implies [I_g] = -[Z_{gg}]^{-1}[Z_{gw}][I_w]$$

Substituindo $[I_g]$ na equação das fases, obtêm-se as matrizes reduzidas equivalentes de fase:

$$[Z_{\text{reduzido}}] = [Z_{ww}] - [Z_{wg}] [Z_{gg}]^{-1} [Z_{gw}]$$

$$[P_{\text{reduzido}}] = [P_{ww}] - [P_{wg}] [P_{gg}]^{-1} [P_{gw}]$$

![Dedução da Redução de Kron](../assets/diagrams/kron_reduction_matrix.png)

#### Impacto Físico do Regime de Aterramento nas Três Famílias de Cabos

1. **Aterramento Contínuo / Ambas as Extremidades (`SolidBothEnds` — Com Kron em $[Z]$):**
   * **Linhas Aéreas Nuas e Redes Compactas:** parte da corrente de defeito fase-terra retorna pelos cabos para-raios/OPGW ou pelo cabo mensageiro, reduzindo a impedância homopolar $Z_0$.
   * **Cabos Isolados Subterrâneos:** o fluxo magnético alternado das correntes de sequência positiva induz forças eletromotrizes longitudinais nas blindagens fechadas pelas duas extremidades, fazendo circular correntes parasitas permanentes $I_s \ne 0$. Na matriz reduzida $[Z_{\text{reduzido}}]$, isso se manifesta simultaneamente por um **aumento na resistência aparente de sequência positiva $R_1$**, uma leve **redução na reatância $X_1$** e uma **forte redução em $Z_0$** (já que as blindagens oferecem caminho de retorno coaxial de baixa reatância próximo às veias), além de introduzir a perda térmica adicional $\lambda_1$ no cálculo de ampacidade.
2. **Aterramento Seccionado / Ponto Único ou *Cross-Bonding* Ideal (`SinglePointBonding` — Sem Kron em $[Z]$):**
   * O circuito longitudinal do condutor de guarda ou da blindagem metálica permanece aberto ($I_g = 0$), impedindo a circulação de corrente longitudinal induzida em regime equilibrado ($\lambda_1 = 0$, maximizando a ampacidade do cabo subterrâneo e eliminando o acréscimo em $R_1$).
   * Eletrostaticamente, entretanto, a blindagem ou guarda permanece referenciada ao potencial de terra ($V_g \approx 0$), mantendo integralmente o confinamento capacitivo $C_0$ nos cabos subterrâneos e a redução eletrostática em $[P]$ nos cabos aéreos.

---

## 7. Componentes Simétricas, Acoplamento Mútuo e Quadripolos ABCD

### 7.1 Transformação de Fortescue e Transposição

Utilizando o operador rotacional $a = e^{j 120^\circ} = -\frac{1}{2} + j\frac{\sqrt{3}}{2}$ e a matriz de Fortescue $[A_s]$:

$$[A_s] = \begin{bmatrix} 1 & 1 & 1 \\ 1 & a^2 & a \\ 1 & a & a^2 \end{bmatrix}, \qquad [Z_{012}] = [A_s]^{-1} [Z_{abc}] [A_s], \qquad [Y_{012}] = [A_s]^{-1} [Y_{abc}] [A_s]$$

Quando o regime **Idealmente Transposto** está selecionado, aplica-se previamente o balanceamento simétrico das matrizes $3 \times 3$ de cada circuito:

$$Z_s = \frac{Z_{aa} + Z_{bb} + Z_{cc}}{3}, \qquad Z_m = \frac{Z_{ab} + Z_{bc} + Z_{ca}}{3} \implies Z_1 = Z_2 = Z_s - Z_m, \quad Z_0 = Z_s + 2 Z_m$$

### 7.2 Acoplamento Mútuo Homopolar em Circuitos Múltiplos

Para dois circuitos trifásicos $p$ e $q$ compartilhando a mesma faixa, torre ou vala, extrai-se o bloco fora da diagonal $[Z_{p,q}]$ ($3 \times 3$) e aplica-se a transformação de Fortescue:

$$[Z_{012,\text{mútua}}] = [A_s]^{-1} [Z_{p,q}] [A_s] \implies Z_{0m} = [Z_{012,\text{mútua}}]_{0,0} = \frac{1}{3} \sum_{u=0}^2 \sum_{v=0}^2 Z_{p,q}(u, v)$$

Analogamente, a capacitância e a admitância mútua homopolar entre os circuitos são obtidas a partir dos acoplamentos capacitivos fora da diagonal $[C_{p,q}]$:

$$C_{0m} = \frac{1}{3} \sum_{u=0}^2 \sum_{v=0}^2 |C_{p,q}(u, v)|, \qquad Y_{0m} = j \omega C_{0m}$$

![Acoplamento em Circuito Duplo](../assets/diagrams/double_circuit_coupling.png)

### 7.3 Parâmetros Distribuídos e Quadripolos Equivalentes ABCD

A partir de $z_1$ ($\Omega/\text{km}$), $y_1$ ($\text{S/km}$) e do comprimento total $L$ ($\text{km}$), determinam-se a impedância característica ($Z_c$), a potência natural de surto ($\text{SIL}$) e a constante de propagação ($\gamma$):

$$Z_c = \sqrt{\frac{z_1}{y_1}}, \qquad \text{SIL} = \frac{V_{\text{base}}^2}{|Z_c|}, \qquad \gamma = \sqrt{z_1 \cdot y_1}$$

* **Modelo $\pi$-Nominal (Linhas Médias):**
  $$Z_{\text{tot}} = z_1 L, \quad Y_{\text{tot}} = y_1 L \implies A_\pi = D_\pi = 1 + \frac{Z_{\text{tot}} Y_{\text{tot}}}{2}, \quad B_\pi = Z_{\text{tot}}, \quad C_\pi = Y_{\text{tot}} \left(1 + \frac{Z_{\text{tot}} Y_{\text{tot}}}{4}\right)$$

* **Modelo Hiperbólico Exato (Linhas Longas):**
  $$A = D = \cosh(\gamma L), \qquad B = Z_c \sinh(\gamma L), \qquad C = \frac{\sinh(\gamma L)}{Z_c}$$

---

## 8. Ampacidade Térmica em Regime Permanente (IEEE 738 e ABNT NBR 11301)

### 8.1 Condutores Aéreos Nus — IEEE Std 738 / ABNT NBR 5422

Em equilíbrio térmico permanente para temperatura superficial do condutor $T_{\text{op}}$ e ambiente $T_{\text{amb}}$ ($\Delta T = T_{\text{op}} - T_{\text{amb}} > 0$), iguala-se a potência dissipada por convecção ($q_c$) e radiação ($q_r$) à soma da absorção solar ($q_s$) e perdas Joule por metro de subcondutor:

$$I_{\text{sub}} = \sqrt{\frac{q_c + q_r - q_s}{R'_{ca}(T_{\text{op}})}}, \qquad I_{\text{fase}} = N \cdot I_{\text{sub}}$$

* **Convecção ($q_c$):** adota o maior valor entre a convecção natural ($q_{cn} = 3{,}645 \rho_f^{0,5} D^{0,75} \Delta T^{1,25}$) e as duas expressões de convecção forçada pelo vento do IEEE Std 738 em função do número de Reynolds $N_{Re}$ e do fator de ângulo do vento $K_{\text{ângulo}}$, com densidade $\rho_f$, viscosidade dinâmica $\mu_f$ e condutividade térmica $k_f$ do ar avaliadas na temperatura de filme $T_f = (T_{\text{op}} + T_{\text{amb}})/2$ e corrigidas pela altitude $H$.
* **Radiação térmica ($q_r$):** lei de Stefan-Boltzmann com emissividade superficial $\varepsilon$:
  $$q_r = 17{,}8 \cdot D \cdot \varepsilon \cdot \left[\left(\frac{T_{\text{op}} + 273{,}15}{100}\right)^4 - \left(\frac{T_{\text{amb}} + 273{,}15}{100}\right)^4\right] \quad [\text{W/m}]$$
* **Ganho solar ($q_s$):** $q_s = \alpha_{\text{sol}} \cdot H_{\text{solar}} \cdot D$ ($\text{W/m}$).

### 8.2 Condutores Semi-Isolados (Rede Compacta) e Cabos Isolados Subterrâneos — ABNT NBR 11301 / IEC 60287

Para condutores dotados de cobertura protetora ou isolação polimérica plena, a ampacidade é determinada pelo circuito térmico equivalente em regime permanente (analogia da lei de Ohm térmica para $n = 1$ condutor carregado por cabo unipolar):

$$I_{\text{sub}} = \sqrt{\frac{\Delta\theta_{\max} - W_d \bigl[0{,}5 \, T_1 + T_2 + T_3 + T_4\bigr] - \Delta\theta_{\text{solar}}}{R'_{ca}(T_{\text{op}}) \, T_1 + R'_{ca}(T_{\text{op}})(1 + \lambda_1)(T_2 + T_3 + T_4)}}, \qquad I_{\text{fase}} = N \cdot I_{\text{sub}}$$

onde $\Delta\theta_{\max} = T_{\text{op}} - T_{\text{amb,ef}}$ (tipicamente $T_{\text{op}} = 90\ ^\circ\text{C}$ para XLPE e EPR, ou $105\ ^\circ\text{C}$ para HEPR) e os parâmetros térmicos são deduzidos como segue:

1. **Resistências térmicas internas radiais ($T_1, T_2, T_3$, em $\text{K}\cdot\text{m/W}$):**
   * **Isolação ou cobertura polimérica ($T_1$):**
     $$T_1 = \frac{\rho_{\text{térm,isol}}}{2\pi} \ln\left(\frac{D_i}{d_c}\right)$$
     onde $\rho_{\text{térm,isol}} = 3{,}5\ \text{K}\cdot\text{m/W}$ para XLPE/EPR/HEPR. Em cabos semi-isolados de rede compacta ($D_i = D_e$ e sem capa externa adicional), $T_2 = T_3 = 0$.
   * **Capa polimérica externa de cabos subterrâneos ($T_3$, com $T_2 = 0$ para cabos unipolares sem armação):**
     $$T_3 = \frac{\rho_{\text{térm,capa}}}{2\pi} \ln\left(\frac{D_e}{D_e - 2 t_{\text{capa}}}\right)$$
     com $\rho_{\text{térm,capa}} = 3{,}5\ \text{K}\cdot\text{m/W}$ (PE/XLPE) ou $5{,}0$ a $6{,}0\ \text{K}\cdot\text{m/W}$ (PVC).

2. **Perdas dielétricas no isolamento ($W_d$, em $\text{W/m}$):**
   $$U_0 = \frac{V_{\text{base}}}{\sqrt{3}}, \qquad W_d = \omega \, C_0 \, U_0^2 \, \tan\delta$$
   Conforme a ABNT NBR 11301, $W_d$ é contabilizada automaticamente em cabos isolados de alta tensão com $U_0 \ge 127\ \text{kV}$ (ex.: classes $132/230\ \text{kV}$) ou quando habilitada manualmente pelo usuário.

3. **Fator de perdas Joule por correntes circulantes na blindagem metálica ($\lambda_1$):**
   Quando a blindagem subterrânea está aterrada continuamente nas duas extremidades (`SolidBothEnds`), a reatância mútua por metro $X_m$ para espaçamento $s$ entre fases e diâmetro médio da blindagem $d_m = 2 R_b$ produz:
   $$X_m = 2 \omega \cdot 10^{-7} \ln\left(\frac{2 s}{d_m}\right) \quad [\Omega/\text{m}], \qquad \lambda_1 = \frac{R'_s}{R'_{ca}(T_{\text{op}})} \cdot \frac{1}{1 + (R'_s / X_m)^2}$$
   Em cabos semi-isolados (sem blindagem) ou cabos subterrâneos com aterramento em ponto único / *cross-bonding* (`SinglePointBonding`), $\lambda_1 = 0$.

4. **Resistência térmica externa ($T_4$) conforme a modalidade de instalação:**
   * **Diretamente Enterrado no Solo (Fórmula de Kennelly + Aquecimento Mútuo por Imagens Térmicas):**
     Para profundidade de enterramento $L_{\text{prof}} = |y_i|$ e resistividade térmica do solo $\rho_{\text{térm,solo}}$, soma-se a resistência própria de Kennelly ao acoplamento térmico mútuo de cada cabo carregado vizinho $k \ne i$ (onde $d_{ik}$ é a distância real entre centros e $d'_{ik} = \sqrt{(x_i - x_k)^2 + (|y_i| + |y_k|)^2}$ é a distância à imagem térmica espelhada na superfície do solo):
     $$u = \frac{2 L_{\text{prof}}}{D_e}, \qquad T_4 = \frac{\rho_{\text{térm,solo}}}{2\pi} \left[\ln\Bigl(u + \sqrt{u^2 - 1}\Bigr) + \sum_{k \ne i} \ln\left(\frac{d'_{ik}}{d_{ik}}\right)\right]$$
   * **Em Eletroduto Enterrado ($T_4 = T_4' + T_4'' + T_4'''$ — ABNT NBR 11301 / IEC 60287-2-1):**
     Soma três parcelas em série:
     1. Camada de ar interna ao duto ($U = 1{,}87$, $V = 0{,}312$, $Y = 0{,}0037$, temperatura média $\theta_m = (T_{\text{op}} + T_{\text{amb}})/2$ e $D_e$ em $\text{mm}$):
        $$T_4' = \frac{U}{1 + 0{,}1 \, (V + Y \theta_m) \, D_e}$$
     2. Parede tubular do eletroduto de diâmetros interno $D_d$, externo $D_o$ e resistividade $\rho_{\text{duto}}$:
        $$T_4'' = \frac{\rho_{\text{duto}}}{2\pi} \ln\left(\frac{D_o}{D_d}\right)$$
     3. Solo externo ao redor do banco de dutos (Kennelly com $u = 2 L_{\text{prof}} / D_o$ e aquecimento mútuo entre dutos):
        $$T_4''' = \frac{\rho_{\text{térm,solo}}}{2\pi} \left[\ln\Bigl(u + \sqrt{u^2 - 1}\Bigr) + \sum_{k \ne i} \ln\left(\frac{d'_{ik}}{d_{ik}}\right)\right]$$
   * **Condutor Semi-Isolado ao Ar Livre (Rede Compacta) ou Cabo em Galeria Subterrânea:**
     Calcula o coeficiente de convecção-radiação livre $h$ conforme a IEC 60287-2-1 ($Z = 0{,}21, E = 3{,}94, g = 0{,}60$ para cabos afastados; $Z = 0{,}96, E = 1{,}25, g = 0{,}20$ para cabos agrupados em trifólio tocante) e resolve iterativamente a elevação superficial $\Delta\theta_s$:
     $$h = \frac{Z}{D_e^g} + E, \qquad T_4 = \frac{1}{\pi \, D_e \, h \, (\Delta\theta_s)^{1/4}}, \qquad \Delta\theta_s = \Delta\theta_{\max} \cdot \frac{T_4}{T_1 + (1 + \lambda_1)(T_2 + T_3) + T_4}$$
     * Para **Condutor Semi-Isolado (Rede Compacta Aérea):** adota $T_{\text{amb,ef}} = T_{\text{amb}}$ e inclui a sobreelevação térmica por radiação solar direta sobre a cobertura polimérica: $\Delta\theta_{\text{solar}} = \alpha_{\text{sol}} \, D_e \, H_{\text{solar}} \, T_4$.
     * Para **Galeria Subterrânea Fechada:** adota a temperatura interna da galeria $T_{\text{amb,ef}} = T_{\text{galeria}}$ e anula a radiação solar ($\Delta\theta_{\text{solar}} = 0$).

---

## 9. Suportabilidade Térmica de Curto-Circuito (IEC 60724 e IEC 60949)

### 9.1 Modelo Adiabático do Condutor Principal (Cabos Nus, Semi-Isolados e Isolados — IEC 60724)

Para curtos-circuitos simétricos ou fase-terra de curta duração $t_{cc}$ (em segundos), a capacidade térmica adiabática entre a temperatura inicial $T_i$ (calculada tanto a frio em $T_{\text{amb}}$ quanto a plena carga em $T_{\text{op}}$) e a temperatura limite admissível $T_{\lim}$ é dada por:

$$k(T_i \to T_{\lim}) = K \sqrt{\ln\left(\frac{T_{\lim} + \beta}{T_i + \beta}\right)} \quad [\text{A}\cdot\text{s}^{1/2}/\text{mm}^2], \qquad I_{cc,\text{adiab}} = \frac{k \cdot S_{\text{ef}}}{\sqrt{t_{cc}}} \cdot 10^{-3} \quad [\text{kA}]$$

A temperatura limite $T_{\lim}$ depende diretamente do tipo de cabo (evitando recozimento nos cabos nus ou degradação termomecânica da isolação polimérica nos cabos semi-isolados e isolados):
* **Condutores Aéreos Nus (CA, CAA, CAL):** $T_{\lim} = 200\ ^\circ\text{C}$ (ou $180\ ^\circ\text{C}$ / $250\ ^\circ\text{C}$ conforme liga/alma; $300\ ^\circ\text{C}$ a $350\ ^\circ\text{C}$ para aço/Alumoweld);
* **Condutores Semi-Isolados (XLPE — NBR 11873) e Cabos Isolados Subterrâneos (XLPE, EPR e HEPR — NBR 7286 / 7287):** $T_{\lim} = 250\ ^\circ\text{C}$.

Constantes físicas normativas dos materiais metálicos:
* **Alumínio 1350 / Ligas Al 6201 e 1120 / Coroa Al de CAA:** $K = 148$, $\beta = 228\ ^\circ\text{C}$;
* **Cobre Eletrolítico:** $K = 226$, $\beta = 234{,}5\ ^\circ\text{C}$;
* **Alumoweld / OPGW:** $K = 98$, $\beta = 215\ ^\circ\text{C}$;
* **Aço Galvanizado:** $K = 78$, $\beta = 202\ ^\circ\text{C}$;
* **Chumbo:** $K = 42$, $\beta = 230\ ^\circ\text{C}$.

### 9.2 Suportabilidade Adiabática e Não-Adiabática da Blindagem Metálica (IEC 60949)

Em cabos isolados subterrâneos, os curtos-circuitos fase-terra escoam total ou parcialmente pelas blindagens metálicas. Primeiramente determinam-se a seção transversal metálica efetiva $S_{\text{blind}}$ e a temperatura limite $T_{\lim,\text{blind}}$ compatível com a capa polimérica externa em contato direto com a blindagem ($250\ ^\circ\text{C}$ para capa em XLPE, $200\ ^\circ\text{C}$ para PVC, $170\ ^\circ\text{C}$ para capa de chumbo e $150\ ^\circ\text{C}$ para polietileno PE/ST7):

* **Blindagem a $k$ fios concêntricos de diâmetro $d_s$ ($\delta = d_s$):**
  $$S_{\text{blind}} = k \cdot \frac{\pi \, d_s^2}{4} \quad [\text{mm}^2]$$
* **Blindagem em fita metálica de espessura $T$, diâmetro externo $d_{s,\text{ext}}$ e sobreposição $z_{\%}$ ($\delta = T$):**
  $$S_{\text{blind}} = \pi \, (d_{s,\text{ext}} - T) \, T \, \left(1 + \frac{z_{\%}}{100}\right) \quad [\text{mm}^2]$$

Como fitas metálicas ($T \approx 0{,}1\ \text{mm}$) e fios finos possuem elevada relação área superficial/volume, parte significativa do calor dissipado durante $t_{cc}$ difunde-se para a isolação interna ($\rho_2, \sigma_2$) e para a capa externa ($\rho_3, \sigma_3$). Pela **IEC 60949**, calcula-se o coeficiente de difusão térmica transitória $M$ e o fator multiplicador não-adiabático $\varepsilon$ (avaliados tanto partindo de $T_{\text{amb}}$ quanto de $T_{\text{blind}}$):

$$M = \frac{F_{\text{contato}}}{2 \, \sigma_1 \, \delta} \left(\sqrt{\frac{\sigma_2}{\rho_2}} + \sqrt{\frac{\sigma_3}{\rho_3}}\right)$$

$$\varepsilon = 1 + 0{,}61 \, M\sqrt{t_{cc}} - 0{,}069 \, (M\sqrt{t_{cc}})^2 + 0{,}0043 \, (M\sqrt{t_{cc}})^3$$

$$I_{cc,\text{blind,IEC60949}} = \varepsilon \cdot I_{cc,\text{blind,adiab}}$$

onde $\sigma_1$ é o calor específico volumétrico do metal da blindagem ($\text{Cobre} = 3{,}45 \times 10^6\ \text{J/(K}\cdot\text{m}^3\text{)}$; $\text{Alumínio} = 2{,}50 \times 10^6\ \text{J/(K}\cdot\text{m}^3\text{)}$), $\sigma_{2,3} = 2{,}40 \times 10^6\ \text{J/(K}\cdot\text{m}^3\text{)}$ para os meios poliméricos adjacentes e $F_{\text{contato}}$ é o fator térmico de contato imperfeito ($0{,}80$ para fita metálica; $0{,}70$ para coroa de fios concêntricos).
