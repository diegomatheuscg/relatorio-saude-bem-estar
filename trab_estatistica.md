# Projeto de Estatística Descritiva

**Tema:** Análise Estatística da Saúde e Hábitos Alimentares da População Adulta Brasileira

---

## (a) Definição do tema e ODS vinculado

**Tema:** "Análise Estatística da Saúde e Hábitos Alimentares da População Adulta Brasileira."

**ODS vinculado:** ODS 3 — Saúde e Bem-Estar.

---

## (b) Motivação/Justificativa para escolha do tema.

As doenças crônicas não transmissíveis — como obesidade, hipertensão, diabetes e doenças cardiovasculares — são responsáveis por mais de 70% das mortes no Brasil, segundo o Ministério da Saúde. Grande parte dessas condições tem relação direta com comportamentos cotidianos como alimentação inadequada e sedentarismo.

Compreender a distribuição desses hábitos na população adulta brasileira é essencial para subsidiar políticas públicas de saúde e orientar estratégias de prevenção.

---

## (c) Uma introdução sobre o tema.

A alimentação e a prática de atividade física são dois dos pilares mais estudados na epidemiologia da saúde pública. Dietas ricas em alimentos naturais e in natura estão associadas à redução do risco de doenças crônicas, enquanto o consumo frequente de alimentos ultraprocessados — como refrigerantes e industrializados — está relacionado ao ganho de peso, inflamação crônica e piora dos indicadores metabólicos.

---

## (d) Objetivo da pesquisa

Verificar e relacionar os dados obtidos para identificar e descrever a qualidade da saúde e os hábitos alimentares da população adulta brasileira residente em capitais, a partir de uma amostra aleatória simples do banco de dados público do VIGITEL 2023, utilizando técnicas de estatística descritiva.

---

## (e) Definição da população a ser pesquisada

**População:** Brasileiros adultos (18 anos ou mais) residentes nas capitais dos 26 estados e no Distrito Federal, entrevistados pelo sistema VIGITEL no ano de 2023.

O banco de dados original contém **21.690 registros válidos**.

---

## (f) Especificar se a pesquisa foi realizada com a população toda ou com uma amostra.

A pesquisa foi realizada com uma **amostra** de **50 pessoas**, sorteadas aleatoriamente dos 21.690 registros obtidos a partir do banco de dados público do VIGITEL 2023 (Sistema de Vigilância de Fatores de Risco e Proteção para Doenças Crônicas por Inquérito Telefônico), disponibilizado pelo Ministério da Saúde.

---

## (g) Tamanho da amostra

A amostra contém **50 indivíduos**, valor que supera o mínimo exigido de 30, garantindo representatividade estatística suficiente para as análises descritivas propostas.

---

## (h) Definir o tipo de amostragem utilizada para recolher a amostra (amostra probabilística ou não probabilística?), justificando a método.

Foi utilizada uma **amostragem probabilística — Amostra Aleatória Simples (AAS) sem reposição**.

**Justificativa em dois níveis:**

**1. No nível do VIGITEL:** a própria coleta original já é probabilística. Os entrevistados foram selecionados aleatoriamente a partir de linhas telefônicas fixas e móveis, garantindo que todos os adultos residentes nas capitais tivessem chance conhecida e não nula de participar. A cobertura é ampla: mais de 95% da população-alvo possui acesso a telefone quando se consideram linhas móveis e fixas.

**2. No nível da amostra deste trabalho:** dos 21.690 registros disponíveis no banco, 50 foram selecionados por meio do algoritmo **Fisher-Yates Shuffle**, implementado em C++. O método garante que cada subconjunto de 50 indivíduos entre os 21.690 possíveis tenha exatamente a mesma probabilidade de ser sorteado — característica definitória da AAS. O gerador de números pseudo-aleatórios utilizado foi o Mersenne Twister (`std::mt19937`), inicializado com entropy real do sistema operacional (`std::random_device`), assegurando imprevisibilidade entre execuções.

---

## (i) Variáveis da pesquisa

A pesquisa contempla **13 variáveis**, distribuídas entre os quatro tipos exigidos:

### Quantitativas Contínuas

| Variável | Código (CSV) | Observação |
|---|---|---|
| Peso (kg) | `q9` | 777 = não sabe; 888 = não informou → NULL |
| Altura (cm) | `q11` | 777 = não sabe; 888 = não informou → NULL |

### Quantitativas Discretas

| Variável | Código (CSV) | Escala |
|---|---|---|
| Idade (anos) | `q6` | Valor inteiro em anos completos |
| Frequência de consumo de fruta | `q27` | 1 a 6 dias/semana, quase nunca, nunca |
| Frequência de consumo de refrigerante | `q29` | 1 a 6 dias/semana, quase nunca, nunca |

### Qualitativas Nominais

| Variável | Código (CSV) | Categorias |
|---|---|---|
| Sexo | `q7` | Masculino / Feminino |
| Consome alimentos naturais | `r301_a` | Sim / Não |
| Consome alimentos industrializados | `r302_a` | Sim / Não |
| Estado conjugal | `civil` | Solteiro / Casado / União estável / Viúvo / Separado |

### Qualitativas Ordinais

| Variável | Código (CSV) | Escala ordenada |
|---|---|---|
| Faixa de escolaridade | `fesc` | 0–8 anos < 9–11 anos < 12 anos e mais |
| Percepção do estado de saúde | `q74` | Muito bom > Bom > Regular > Ruim > Muito ruim |
| Frequência de prática de exercício | `q42` | 1–2 < 3–4 < 5–6 < todos os dias |

---

## (j) Coleta de dados

Os dados foram coletados do banco de dados público **VIGITEL 2023**, disponibilizado pelo Ministério da Saúde do Brasil. Trata-se de uma base de dados secundária, de acesso aberto, o que dispensa a aplicação de questionário próprio. O instrumento original (questionário VIGITEL) é padronizado, validado e aplicado anualmente desde 2006, com supervisão técnica do Ministério da Saúde.

---

## (p) Texto de conclusão

### Introdução ao contexto

Este trabalho analisou estatisticamente uma amostra aleatória simples de **50 indivíduos** extraída do banco de dados público do VIGITEL 2023, que contém 21.690 entrevistados residentes nas capitais brasileiras. O objetivo foi descrever e relacionar variáveis de saúde e hábitos alimentares da população adulta, utilizando ferramentas de estatística descritiva.

### Perfil da amostra

A amostra foi composta majoritariamente por mulheres (62%) e apresentou distribuição etária ampla, com mediana de 48,5 anos e desvio padrão de 18,35 anos — refletindo a heterogeneidade característica do VIGITEL. O estado conjugal mais frequente foi casado legalmente (42%), seguido de solteiro (26%). Em relação à escolaridade, 42% dos entrevistados possuíam 12 anos ou mais de estudo, enquanto 24% tinham até 8 anos, indicando um perfil com considerável variação socioeconômica.

### Perfil corporal

O peso médio da amostra foi de **71,12 kg** (mediana de 68 kg, desvio padrão de 17,26 kg), com um outlier identificado de 128 kg. A altura média foi de **165,6 cm** (mediana de 166 cm, desvio padrão de 11,59 cm), sem outliers. A análise dos boxplots de peso e idade (item o) evidenciou que a distribuição do peso apresenta assimetria positiva com um caso extremo de obesidade grave, enquanto a distribuição etária é simétrica e sem anomalias, cobrindo todo o espectro adulto.

### Hábitos alimentares

Os dados revelam um padrão alimentar predominantemente positivo em relação ao consumo de frutas: **40% dos entrevistados consomem frutas todos os dias**, e apenas 8% relatam consumo raro ("quase nunca"). Esse resultado é favorável à saúde, pois o consumo regular de frutas está associado à redução do risco de doenças crônicas.

Em contrapartida, o consumo de refrigerantes apresentou um perfil mais preocupante: **32% relatam ingestão de 1 a 2 dias por semana** e **12% consomem todos os dias**, totalizando 58% com algum consumo semanal de refrigerante — bebida associada ao ganho de peso e ao aumento do risco de diabetes tipo 2.

Quanto ao tipo de alimentação, **54% declararam não consumir alimentos naturais** regularmente, ao passo que **76% afirmaram não consumir alimentos industrializados** — aparentemente contraditório, mas que pode refletir o consumo elevado de alimentos mistos (nem plenamente naturais, nem reconhecidamente industrializados). A tabela de frequência de alimentos naturais e industrializados (item k) aponta para um perfil alimentar que ainda necessita de estímulo ao consumo de alimentos in natura.

### Prática de exercício

Todos os 50 entrevistados que responderam à questão q42 **praticam exercício ao menos 1 vez por semana**, sendo que 58% praticam de 1 a 2 dias por semana e 42% de 3 a 4 dias. Nenhum relatou exercício diário ou de 5 a 6 dias semanais nesta amostra — o que pode indicar que os praticantes mais assíduos estão sub-representados, ou que a variável q42 captura apenas quem atinge certo limiar de prática regular.

### Percepção de saúde

A percepção do estado de saúde, variável qualitativa ordinal analisada na tabela correspondente (item k), revelou que **62% dos entrevistados avaliam sua saúde como "muito boa" ou "boa"**, enquanto **32% a classificam como "regular"** e apenas 6% como "ruim" ou "muito ruim". Esse resultado é positivo, mas o expressivo percentual de autopercepção "regular" merece atenção, especialmente quando cruzado com os hábitos alimentares inadequados identificados.

### Considerações finais

Em síntese, a amostra analisada apresenta um perfil adulto com hábitos razoavelmente saudáveis em relação ao consumo de frutas e à prática de exercício físico, mas com margem relevante de melhoria no consumo de refrigerantes e na adoção de alimentação predominantemente natural. A maioria avalia sua saúde positivamente, o que pode indicar tanto um estado real de saúde razoável quanto uma tendência à superestimação do próprio bem-estar — fenômeno documentado na literatura epidemiológica.

As limitações desta análise incluem o tamanho da amostra (50 indivíduos de um universo de 21.690), a natureza autodeclarada dos dados do VIGITEL e o recorte geográfico restrito às capitais, o que impede a generalização para a população rural ou de municípios menores.