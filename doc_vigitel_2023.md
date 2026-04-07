# Documentação de Consultas SQL

> **Banco de dados:** `vigitel_dados`  
> **Amostra:** 50 pessoas sorteadas aleatoriamente de 21.690 registros  
> **Gerado por:** `vigitel_parser.cpp`

---

## Sumário

1. [Lógica do Sorteio Aleatório](#1-lógica-do-sorteio-aleatório)
2. [Estrutura da Tabela](#2-estrutura-da-tabela)
3. [Consultas — Peso](#3-consultas--peso)
4. [Consultas — Altura](#4-consultas--altura)
5. [Consultas — Idade](#5-consultas--idade)
6. [Consultas — Sexo](#6-consultas--sexo)
7. [Consultas — Frequência de Consumo de Fruta](#7-consultas--frequência-de-consumo-de-fruta)
8. [Consultas — Frequência de Consumo de Refrigerante](#8-consultas--frequência-de-consumo-de-refrigerante)
9. [Consultas — Frequência de Exercício](#9-consultas--frequência-de-exercício)
10. [Consultas — Alimentos Naturais](#10-consultas--alimentos-naturais)
11. [Consultas — Alimentos Industrializados](#11-consultas--alimentos-industrializados)
12. [Consultas — Faixa de Escolaridade](#12-consultas--faixa-de-escolaridade)
13. [Consultas — Percepção de Saúde](#13-consultas--percepção-de-saúde)
14. [Consultas — Estado Conjugal](#14-consultas--estado-conjugal)

---

## 1. Lógica do Sorteio Aleatório

O sorteio é implementado em C++ no arquivo `vigitel_parser.cpp` e segue a técnica chamada **Fisher-Yates Shuffle** (embaralhamento de Knuth), considerada o padrão-ouro para amostragens aleatórias uniformes.

### Por que não simplesmente pular linhas aleatórias?

Uma abordagem ingênua seria gerar 50 números aleatórios e pular para essas linhas no CSV. O problema é que há risco de **colisão** (sortear o mesmo índice duas vezes) e a distribuição não seria perfeitamente uniforme. O Fisher-Yates garante que cada subconjunto de 50 pessoas tem exatamente a mesma probabilidade de ser escolhido.

### Propriedades da amostra

| Propriedade | Detalhe |
|---|---|
| **Tipo de amostragem** | Aleatória simples sem reposição |
| **Gerador de números** | Mersenne Twister (`std::mt19937`) |
| **Semente** | `std::random_device` — entropy real do SO, diferente a cada execução |
| **Uniformidade** | Cada combinação de 50 pessoas entre 21.690 tem probabilidade igual de C(21690, 50)⁻¹ |
| **Reprodutibilidade** | Não reproduzível por padrão (semente aleatória). Para fixar, substitua `rd()` por uma constante na linha do `mt19937` |

### Trecho do código responsável

```cpp
const size_t SAMPLE_SIZE = 50;

std::random_device rd;           // entropy real do sistema operacional
std::mt19937 rng(rd());          // gerador Mersenne Twister inicializado com essa entropy

std::vector<size_t> indices(pessoas.size());
std::iota(indices.begin(), indices.end(), 0);   // preenche [0, 1, 2, ..., N-1]
std::shuffle(indices.begin(), indices.end(), rng); // embaralha (Fisher-Yates)
indices.resize(SAMPLE_SIZE);                    // mantém só os 50 primeiros
std::sort(indices.begin(), indices.end());      // reordena para preservar sequência
```

---

## 2. Estrutura da Tabela

```sql
CREATE TABLE IF NOT EXISTS vigitel_dados (
    id                       SERIAL PRIMARY KEY,
    chave                    VARCHAR(50)  NOT NULL UNIQUE,
    peso_kg                  NUMERIC(5,1),
    altura_cm                NUMERIC(5,1),
    idade_anos               SMALLINT,
    sexo                     VARCHAR(15),
    freq_fruta               VARCHAR(30),
    freq_refrigerante        VARCHAR(30),
    freq_exercicio           VARCHAR(30),
    alimento_natural         VARCHAR(5),
    alimento_industrializado VARCHAR(5),
    faixa_escolaridade       VARCHAR(20),
    percepcao_saude          VARCHAR(15),
    estado_conjugal          VARCHAR(30)
);
```

| Coluna | Origem (CSV) | Tipo | Observação |
|---|---|---|---|
| `chave` | `chave` | VARCHAR(50) | Identificador único do entrevistado |
| `peso_kg` | `q9` | NUMERIC(5,1) | NULL se 777 (não sabe) ou 888 (não informou) |
| `altura_cm` | `q11` | NUMERIC(5,1) | NULL se 777 ou 888 |
| `idade_anos` | `q6` | SMALLINT | Anos completos |
| `sexo` | `q7` | VARCHAR(15) | Masculino / Feminino |
| `freq_fruta` | `q27` | VARCHAR(30) | Frequência semanal de consumo |
| `freq_refrigerante` | `q29` | VARCHAR(30) | Frequência semanal de consumo |
| `freq_exercicio` | `q42` | VARCHAR(30) | Frequência semanal de prática |
| `alimento_natural` | `r301_a` | VARCHAR(5) | Sim / Não |
| `alimento_industrializado` | `r302_a` | VARCHAR(5) | Sim / Não |
| `faixa_escolaridade` | `fesc` | VARCHAR(20) | Faixa em anos de estudo |
| `percepcao_saude` | `q74` | VARCHAR(15) | NULL se 777 ou 888 |
| `estado_conjugal` | `civil` | VARCHAR(30) | NULL se 888 |

---

## 3. Consultas — Peso

Variável **quantitativa contínua** agrupada em classes de amplitude 10 kg.  
Inclui frequência acumulada (fi_acumulada) — útil para percentis e ogiva.

### Geral

```sql
WITH classes AS (
    SELECT
        peso_kg,
        CASE
            WHEN peso_kg <  50 THEN 1
            WHEN peso_kg <  60 THEN 2
            WHEN peso_kg <  70 THEN 3
            WHEN peso_kg <  80 THEN 4
            WHEN peso_kg <  90 THEN 5
            WHEN peso_kg < 100 THEN 6
            WHEN peso_kg < 110 THEN 7
            ELSE                    8
        END AS ordem,
        CASE
            WHEN peso_kg <  50 THEN '1. < 50 kg'
            WHEN peso_kg <  60 THEN '2. 50 |-- 60 kg'
            WHEN peso_kg <  70 THEN '3. 60 |-- 70 kg'
            WHEN peso_kg <  80 THEN '4. 70 |-- 80 kg'
            WHEN peso_kg <  90 THEN '5. 80 |-- 90 kg'
            WHEN peso_kg < 100 THEN '6. 90 |-- 100 kg'
            WHEN peso_kg < 110 THEN '7. 100 |-- 110 kg'
            ELSE                    '8. >= 110 kg'
        END AS classe_peso
    FROM vigitel_dados
    WHERE peso_kg IS NOT NULL
)
SELECT
    classe_peso,
    COUNT(*)                                                     AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)          AS fr_relativa_pct,
    SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))                     AS fi_acumulada,
    ROUND(SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))
          * 100.0 / SUM(COUNT(*)) OVER (), 2)                   AS fr_acumulada_pct
FROM classes
GROUP BY classe_peso, ordem
ORDER BY ordem;
```

### Masculino

```sql
WITH classes AS (
    SELECT
        peso_kg,
        CASE
            WHEN peso_kg <  50 THEN 1
            WHEN peso_kg <  60 THEN 2
            WHEN peso_kg <  70 THEN 3
            WHEN peso_kg <  80 THEN 4
            WHEN peso_kg <  90 THEN 5
            WHEN peso_kg < 100 THEN 6
            WHEN peso_kg < 110 THEN 7
            ELSE                    8
        END AS ordem,
        CASE
            WHEN peso_kg <  50 THEN '1. < 50 kg'
            WHEN peso_kg <  60 THEN '2. 50 |-- 60 kg'
            WHEN peso_kg <  70 THEN '3. 60 |-- 70 kg'
            WHEN peso_kg <  80 THEN '4. 70 |-- 80 kg'
            WHEN peso_kg <  90 THEN '5. 80 |-- 90 kg'
            WHEN peso_kg < 100 THEN '6. 90 |-- 100 kg'
            WHEN peso_kg < 110 THEN '7. 100 |-- 110 kg'
            ELSE                    '8. >= 110 kg'
        END AS classe_peso
    FROM vigitel_dados
    WHERE peso_kg IS NOT NULL
      AND sexo = 'Masculino'
)
SELECT
    classe_peso,
    COUNT(*)                                                     AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)          AS fr_relativa_pct,
    SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))                     AS fi_acumulada,
    ROUND(SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))
          * 100.0 / SUM(COUNT(*)) OVER (), 2)                   AS fr_acumulada_pct
FROM classes
GROUP BY classe_peso, ordem
ORDER BY ordem;
```

### Feminino

```sql
WITH classes AS (
    SELECT
        peso_kg,
        CASE
            WHEN peso_kg <  50 THEN 1
            WHEN peso_kg <  60 THEN 2
            WHEN peso_kg <  70 THEN 3
            WHEN peso_kg <  80 THEN 4
            WHEN peso_kg <  90 THEN 5
            WHEN peso_kg < 100 THEN 6
            WHEN peso_kg < 110 THEN 7
            ELSE                    8
        END AS ordem,
        CASE
            WHEN peso_kg <  50 THEN '1. < 50 kg'
            WHEN peso_kg <  60 THEN '2. 50 |-- 60 kg'
            WHEN peso_kg <  70 THEN '3. 60 |-- 70 kg'
            WHEN peso_kg <  80 THEN '4. 70 |-- 80 kg'
            WHEN peso_kg <  90 THEN '5. 80 |-- 90 kg'
            WHEN peso_kg < 100 THEN '6. 90 |-- 100 kg'
            WHEN peso_kg < 110 THEN '7. 100 |-- 110 kg'
            ELSE                    '8. >= 110 kg'
        END AS classe_peso
    FROM vigitel_dados
    WHERE peso_kg IS NOT NULL
      AND sexo = 'Feminino'
)
SELECT
    classe_peso,
    COUNT(*)                                                     AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)          AS fr_relativa_pct,
    SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))                     AS fi_acumulada,
    ROUND(SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))
          * 100.0 / SUM(COUNT(*)) OVER (), 2)                   AS fr_acumulada_pct
FROM classes
GROUP BY classe_peso, ordem
ORDER BY ordem;
```

---

## 4. Consultas — Altura

Variável **quantitativa contínua** agrupada em classes de amplitude 10 cm.  
Inclui frequência acumulada.

### Geral

```sql
WITH classes AS (
    SELECT
        altura_cm,
        CASE
            WHEN altura_cm < 150 THEN 1
            WHEN altura_cm < 160 THEN 2
            WHEN altura_cm < 170 THEN 3
            WHEN altura_cm < 180 THEN 4
            WHEN altura_cm < 190 THEN 5
            ELSE                      6
        END AS ordem,
        CASE
            WHEN altura_cm < 150 THEN '1. < 150 cm'
            WHEN altura_cm < 160 THEN '2. 150 |-- 160 cm'
            WHEN altura_cm < 170 THEN '3. 160 |-- 170 cm'
            WHEN altura_cm < 180 THEN '4. 170 |-- 180 cm'
            WHEN altura_cm < 190 THEN '5. 180 |-- 190 cm'
            ELSE                      '6. >= 190 cm'
        END AS classe_altura
    FROM vigitel_dados
    WHERE altura_cm IS NOT NULL
)
SELECT
    classe_altura,
    COUNT(*)                                                     AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)          AS fr_relativa_pct,
    SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))                     AS fi_acumulada,
    ROUND(SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))
          * 100.0 / SUM(COUNT(*)) OVER (), 2)                   AS fr_acumulada_pct
FROM classes
GROUP BY classe_altura, ordem
ORDER BY ordem;
```

### Masculino

```sql
WITH classes AS (
    SELECT
        altura_cm,
        CASE
            WHEN altura_cm < 150 THEN 1
            WHEN altura_cm < 160 THEN 2
            WHEN altura_cm < 170 THEN 3
            WHEN altura_cm < 180 THEN 4
            WHEN altura_cm < 190 THEN 5
            ELSE                      6
        END AS ordem,
        CASE
            WHEN altura_cm < 150 THEN '1. < 150 cm'
            WHEN altura_cm < 160 THEN '2. 150 |-- 160 cm'
            WHEN altura_cm < 170 THEN '3. 160 |-- 170 cm'
            WHEN altura_cm < 180 THEN '4. 170 |-- 180 cm'
            WHEN altura_cm < 190 THEN '5. 180 |-- 190 cm'
            ELSE                      '6. >= 190 cm'
        END AS classe_altura
    FROM vigitel_dados
    WHERE altura_cm IS NOT NULL
      AND sexo = 'Masculino'
)
SELECT
    classe_altura,
    COUNT(*)                                                     AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)          AS fr_relativa_pct,
    SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))                     AS fi_acumulada,
    ROUND(SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))
          * 100.0 / SUM(COUNT(*)) OVER (), 2)                   AS fr_acumulada_pct
FROM classes
GROUP BY classe_altura, ordem
ORDER BY ordem;
```

### Feminino

```sql
WITH classes AS (
    SELECT
        altura_cm,
        CASE
            WHEN altura_cm < 150 THEN 1
            WHEN altura_cm < 160 THEN 2
            WHEN altura_cm < 170 THEN 3
            WHEN altura_cm < 180 THEN 4
            WHEN altura_cm < 190 THEN 5
            ELSE                      6
        END AS ordem,
        CASE
            WHEN altura_cm < 150 THEN '1. < 150 cm'
            WHEN altura_cm < 160 THEN '2. 150 |-- 160 cm'
            WHEN altura_cm < 170 THEN '3. 160 |-- 170 cm'
            WHEN altura_cm < 180 THEN '4. 170 |-- 180 cm'
            WHEN altura_cm < 190 THEN '5. 180 |-- 190 cm'
            ELSE                      '6. >= 190 cm'
        END AS classe_altura
    FROM vigitel_dados
    WHERE altura_cm IS NOT NULL
      AND sexo = 'Feminino'
)
SELECT
    classe_altura,
    COUNT(*)                                                     AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)          AS fr_relativa_pct,
    SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))                     AS fi_acumulada,
    ROUND(SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))
          * 100.0 / SUM(COUNT(*)) OVER (), 2)                   AS fr_acumulada_pct
FROM classes
GROUP BY classe_altura, ordem
ORDER BY ordem;
```

---

## 5. Consultas — Idade

Variável **quantitativa discreta** agrupada em classes de amplitude 10 anos.  
Inclui frequência acumulada.

### Geral

```sql
WITH classes AS (
    SELECT
        idade_anos,
        CASE
            WHEN idade_anos <  20 THEN 1
            WHEN idade_anos <  30 THEN 2
            WHEN idade_anos <  40 THEN 3
            WHEN idade_anos <  50 THEN 4
            WHEN idade_anos <  60 THEN 5
            WHEN idade_anos <  70 THEN 6
            WHEN idade_anos <  80 THEN 7
            WHEN idade_anos <  90 THEN 8
            ELSE                       9
        END AS ordem,
        CASE
            WHEN idade_anos <  20 THEN '1. < 20 anos'
            WHEN idade_anos <  30 THEN '2. 20 |-- 30 anos'
            WHEN idade_anos <  40 THEN '3. 30 |-- 40 anos'
            WHEN idade_anos <  50 THEN '4. 40 |-- 50 anos'
            WHEN idade_anos <  60 THEN '5. 50 |-- 60 anos'
            WHEN idade_anos <  70 THEN '6. 60 |-- 70 anos'
            WHEN idade_anos <  80 THEN '7. 70 |-- 80 anos'
            WHEN idade_anos <  90 THEN '8. 80 |-- 90 anos'
            ELSE                       '9. >= 90 anos'
        END AS classe_idade
    FROM vigitel_dados
    WHERE idade_anos IS NOT NULL
)
SELECT
    classe_idade,
    COUNT(*)                                                     AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)          AS fr_relativa_pct,
    SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))                     AS fi_acumulada,
    ROUND(SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))
          * 100.0 / SUM(COUNT(*)) OVER (), 2)                   AS fr_acumulada_pct
FROM classes
GROUP BY classe_idade, ordem
ORDER BY ordem;
```

### Masculino

```sql
WITH classes AS (
    SELECT
        idade_anos,
        CASE
            WHEN idade_anos <  20 THEN 1
            WHEN idade_anos <  30 THEN 2
            WHEN idade_anos <  40 THEN 3
            WHEN idade_anos <  50 THEN 4
            WHEN idade_anos <  60 THEN 5
            WHEN idade_anos <  70 THEN 6
            WHEN idade_anos <  80 THEN 7
            WHEN idade_anos <  90 THEN 8
            ELSE                       9
        END AS ordem,
        CASE
            WHEN idade_anos <  20 THEN '1. < 20 anos'
            WHEN idade_anos <  30 THEN '2. 20 |-- 30 anos'
            WHEN idade_anos <  40 THEN '3. 30 |-- 40 anos'
            WHEN idade_anos <  50 THEN '4. 40 |-- 50 anos'
            WHEN idade_anos <  60 THEN '5. 50 |-- 60 anos'
            WHEN idade_anos <  70 THEN '6. 60 |-- 70 anos'
            WHEN idade_anos <  80 THEN '7. 70 |-- 80 anos'
            WHEN idade_anos <  90 THEN '8. 80 |-- 90 anos'
            ELSE                       '9. >= 90 anos'
        END AS classe_idade
    FROM vigitel_dados
    WHERE idade_anos IS NOT NULL
      AND sexo = 'Masculino'
)
SELECT
    classe_idade,
    COUNT(*)                                                     AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)          AS fr_relativa_pct,
    SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))                     AS fi_acumulada,
    ROUND(SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))
          * 100.0 / SUM(COUNT(*)) OVER (), 2)                   AS fr_acumulada_pct
FROM classes
GROUP BY classe_idade, ordem
ORDER BY ordem;
```

### Feminino

```sql
WITH classes AS (
    SELECT
        idade_anos,
        CASE
            WHEN idade_anos <  20 THEN 1
            WHEN idade_anos <  30 THEN 2
            WHEN idade_anos <  40 THEN 3
            WHEN idade_anos <  50 THEN 4
            WHEN idade_anos <  60 THEN 5
            WHEN idade_anos <  70 THEN 6
            WHEN idade_anos <  80 THEN 7
            WHEN idade_anos <  90 THEN 8
            ELSE                       9
        END AS ordem,
        CASE
            WHEN idade_anos <  20 THEN '1. < 20 anos'
            WHEN idade_anos <  30 THEN '2. 20 |-- 30 anos'
            WHEN idade_anos <  40 THEN '3. 30 |-- 40 anos'
            WHEN idade_anos <  50 THEN '4. 40 |-- 50 anos'
            WHEN idade_anos <  60 THEN '5. 50 |-- 60 anos'
            WHEN idade_anos <  70 THEN '6. 60 |-- 70 anos'
            WHEN idade_anos <  80 THEN '7. 70 |-- 80 anos'
            WHEN idade_anos <  90 THEN '8. 80 |-- 90 anos'
            ELSE                       '9. >= 90 anos'
        END AS classe_idade
    FROM vigitel_dados
    WHERE idade_anos IS NOT NULL
      AND sexo = 'Feminino'
)
SELECT
    classe_idade,
    COUNT(*)                                                     AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)          AS fr_relativa_pct,
    SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))                     AS fi_acumulada,
    ROUND(SUM(COUNT(*)) OVER (ORDER BY MIN(ordem))
          * 100.0 / SUM(COUNT(*)) OVER (), 2)                   AS fr_acumulada_pct
FROM classes
GROUP BY classe_idade, ordem
ORDER BY ordem;
```

---

## 6. Consultas — Sexo

Variável **qualitativa nominal** com dois níveis: Masculino e Feminino.

### Geral

```sql
SELECT
    sexo                                                        AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE sexo IS NOT NULL
GROUP BY sexo
ORDER BY fi_absoluta DESC;
```

> Sexo não possui desagregação por gênero (ela mesma é a variável de corte).  
> Use-a como filtro nas demais consultas (`AND sexo = 'Masculino'` / `'Feminino'`).

---

## 7. Consultas — Frequência de Consumo de Fruta

Variável **quantitativa discreta** com escala ordinal de 6 níveis.

### Geral

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('1 a 2 dias/semana', 1),
        ('3 a 4 dias/semana', 2),
        ('5 a 6 dias/semana', 3),
        ('Todos os dias',     4),
        ('Quase nunca',       5),
        ('Nunca',             6)
)
SELECT
    d.freq_fruta                                                AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.freq_fruta
WHERE d.freq_fruta IS NOT NULL
GROUP BY d.freq_fruta, o.ordem
ORDER BY o.ordem;
```

### Masculino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('1 a 2 dias/semana', 1),
        ('3 a 4 dias/semana', 2),
        ('5 a 6 dias/semana', 3),
        ('Todos os dias',     4),
        ('Quase nunca',       5),
        ('Nunca',             6)
)
SELECT
    d.freq_fruta                                                AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.freq_fruta
WHERE d.freq_fruta IS NOT NULL
  AND d.sexo = 'Masculino'
GROUP BY d.freq_fruta, o.ordem
ORDER BY o.ordem;
```

### Feminino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('1 a 2 dias/semana', 1),
        ('3 a 4 dias/semana', 2),
        ('5 a 6 dias/semana', 3),
        ('Todos os dias',     4),
        ('Quase nunca',       5),
        ('Nunca',             6)
)
SELECT
    d.freq_fruta                                                AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.freq_fruta
WHERE d.freq_fruta IS NOT NULL
  AND d.sexo = 'Feminino'
GROUP BY d.freq_fruta, o.ordem
ORDER BY o.ordem;
```

---

## 8. Consultas — Frequência de Consumo de Refrigerante

Variável **quantitativa discreta** com escala ordinal de 6 níveis.

### Geral

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('1 a 2 dias/semana', 1),
        ('3 a 4 dias/semana', 2),
        ('5 a 6 dias/semana', 3),
        ('Todos os dias',     4),
        ('Quase nunca',       5),
        ('Nunca',             6)
)
SELECT
    d.freq_refrigerante                                         AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.freq_refrigerante
WHERE d.freq_refrigerante IS NOT NULL
GROUP BY d.freq_refrigerante, o.ordem
ORDER BY o.ordem;
```

### Masculino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('1 a 2 dias/semana', 1),
        ('3 a 4 dias/semana', 2),
        ('5 a 6 dias/semana', 3),
        ('Todos os dias',     4),
        ('Quase nunca',       5),
        ('Nunca',             6)
)
SELECT
    d.freq_refrigerante                                         AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.freq_refrigerante
WHERE d.freq_refrigerante IS NOT NULL
  AND d.sexo = 'Masculino'
GROUP BY d.freq_refrigerante, o.ordem
ORDER BY o.ordem;
```

### Feminino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('1 a 2 dias/semana', 1),
        ('3 a 4 dias/semana', 2),
        ('5 a 6 dias/semana', 3),
        ('Todos os dias',     4),
        ('Quase nunca',       5),
        ('Nunca',             6)
)
SELECT
    d.freq_refrigerante                                         AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.freq_refrigerante
WHERE d.freq_refrigerante IS NOT NULL
  AND d.sexo = 'Feminino'
GROUP BY d.freq_refrigerante, o.ordem
ORDER BY o.ordem;
```

---

## 9. Consultas — Frequência de Exercício

Variável **quantitativa discreta** com escala ordinal de 4 níveis.  
Registros com `freq_exercicio IS NULL` indicam sedentarismo (não pratica).

### Geral

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('0 dias/semana', NULL),
        ('1 a 2 dias/semana', 1),
        ('3 a 4 dias/semana', 2),
        ('5 a 6 dias/semana', 3),
        ('Todos os dias',     4)
)
SELECT
    d.freq_exercicio                                            AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.freq_exercicio
WHERE d.freq_exercicio IS NOT NULL
GROUP BY d.freq_exercicio, o.ordem
ORDER BY o.ordem;
```

### Masculino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('0 dias/semana', NULL),
        ('1 a 2 dias/semana', 1),
        ('3 a 4 dias/semana', 2),
        ('5 a 6 dias/semana', 3),
        ('Todos os dias',     4)
)
SELECT
    d.freq_exercicio                                            AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.freq_exercicio
WHERE d.freq_exercicio IS NOT NULL
  AND d.sexo = 'Masculino'
GROUP BY d.freq_exercicio, o.ordem
ORDER BY o.ordem;
```

### Feminino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('0 dias/semana', NULL),
        ('1 a 2 dias/semana', 1),
        ('3 a 4 dias/semana', 2),
        ('5 a 6 dias/semana', 3),
        ('Todos os dias',     4)
)
SELECT
    d.freq_exercicio                                            AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.freq_exercicio
WHERE d.freq_exercicio IS NOT NULL
  AND d.sexo = 'Feminino'
GROUP BY d.freq_exercicio, o.ordem
ORDER BY o.ordem;
```

---

## 10. Consultas — Alimentos Naturais

Variável **qualitativa nominal** binária (Sim / Não).

### Geral

```sql
SELECT
    alimento_natural                                            AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE alimento_natural IS NOT NULL
GROUP BY alimento_natural
ORDER BY fi_absoluta DESC;
```

### Masculino

```sql
SELECT
    alimento_natural                                            AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE alimento_natural IS NOT NULL
  AND sexo = 'Masculino'
GROUP BY alimento_natural
ORDER BY fi_absoluta DESC;
```

### Feminino

```sql
SELECT
    alimento_natural                                            AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE alimento_natural IS NOT NULL
  AND sexo = 'Feminino'
GROUP BY alimento_natural
ORDER BY fi_absoluta DESC;
```

---

## 11. Consultas — Alimentos Industrializados

Variável **qualitativa nominal** binária (Sim / Não).

### Geral

```sql
SELECT
    alimento_industrializado                                    AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE alimento_industrializado IS NOT NULL
GROUP BY alimento_industrializado
ORDER BY fi_absoluta DESC;
```

### Masculino

```sql
SELECT
    alimento_industrializado                                    AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE alimento_industrializado IS NOT NULL
  AND sexo = 'Masculino'
GROUP BY alimento_industrializado
ORDER BY fi_absoluta DESC;
```

### Feminino

```sql
SELECT
    alimento_industrializado                                    AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE alimento_industrializado IS NOT NULL
  AND sexo = 'Feminino'
GROUP BY alimento_industrializado
ORDER BY fi_absoluta DESC;
```

---

## 12. Consultas — Faixa de Escolaridade

Variável **qualitativa ordinal** com 3 níveis ordenados por anos de estudo.

### Geral

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('0 a 8 anos',    1),
        ('9 a 11 anos',   2),
        ('12 anos e mais',3)
)
SELECT
    d.faixa_escolaridade                                        AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.faixa_escolaridade
WHERE d.faixa_escolaridade IS NOT NULL
GROUP BY d.faixa_escolaridade, o.ordem
ORDER BY o.ordem;
```

### Masculino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('0 a 8 anos',    1),
        ('9 a 11 anos',   2),
        ('12 anos e mais',3)
)
SELECT
    d.faixa_escolaridade                                        AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.faixa_escolaridade
WHERE d.faixa_escolaridade IS NOT NULL
  AND d.sexo = 'Masculino'
GROUP BY d.faixa_escolaridade, o.ordem
ORDER BY o.ordem;
```

### Feminino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('0 a 8 anos',    1),
        ('9 a 11 anos',   2),
        ('12 anos e mais',3)
)
SELECT
    d.faixa_escolaridade                                        AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.faixa_escolaridade
WHERE d.faixa_escolaridade IS NOT NULL
  AND d.sexo = 'Feminino'
GROUP BY d.faixa_escolaridade, o.ordem
ORDER BY o.ordem;
```

---

## 13. Consultas — Percepção de Saúde

Variável **qualitativa ordinal** com 5 níveis do melhor ao pior estado percebido.  
Valores 777 (não sabe) e 888 (não quis informar) são armazenados como NULL.

### Geral

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('Muito bom',  1),
        ('Bom',        2),
        ('Regular',    3),
        ('Ruim',       4),
        ('Muito ruim', 5)
)
SELECT
    d.percepcao_saude                                           AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.percepcao_saude
WHERE d.percepcao_saude IS NOT NULL
GROUP BY d.percepcao_saude, o.ordem
ORDER BY o.ordem;
```

### Masculino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('Muito bom',  1),
        ('Bom',        2),
        ('Regular',    3),
        ('Ruim',       4),
        ('Muito ruim', 5)
)
SELECT
    d.percepcao_saude                                           AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.percepcao_saude
WHERE d.percepcao_saude IS NOT NULL
  AND d.sexo = 'Masculino'
GROUP BY d.percepcao_saude, o.ordem
ORDER BY o.ordem;
```

### Feminino

```sql
WITH ordem_ref (categoria, ordem) AS (
    VALUES
        ('Muito bom',  1),
        ('Bom',        2),
        ('Regular',    3),
        ('Ruim',       4),
        ('Muito ruim', 5)
)
SELECT
    d.percepcao_saude                                           AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados d
JOIN ordem_ref o ON o.categoria = d.percepcao_saude
WHERE d.percepcao_saude IS NOT NULL
  AND d.sexo = 'Feminino'
GROUP BY d.percepcao_saude, o.ordem
ORDER BY o.ordem;
```

---

## 14. Consultas — Estado Conjugal

Variável **qualitativa nominal** com 5 categorias.  
Valor 888 (não quis informar) é armazenado como NULL.

### Geral

```sql
SELECT
    estado_conjugal                                             AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE estado_conjugal IS NOT NULL
GROUP BY estado_conjugal
ORDER BY fi_absoluta DESC;
```

### Masculino

```sql
SELECT
    estado_conjugal                                             AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE estado_conjugal IS NOT NULL
  AND sexo = 'Masculino'
GROUP BY estado_conjugal
ORDER BY fi_absoluta DESC;
```

### Feminino

```sql
SELECT
    estado_conjugal                                             AS categoria,
    COUNT(*)                                                    AS fi_absoluta,
    ROUND(COUNT(*) * 100.0 / SUM(COUNT(*)) OVER (), 2)         AS fr_relativa_pct
FROM vigitel_dados
WHERE estado_conjugal IS NOT NULL
  AND sexo = 'Feminino'
GROUP BY estado_conjugal
ORDER BY fi_absoluta DESC;
```