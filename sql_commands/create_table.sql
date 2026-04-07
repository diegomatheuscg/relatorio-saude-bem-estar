-- ============================================================
--  DDL: criação da tabela vigitel_dados
--  Gerado por vigitel_parser.cpp
-- ============================================================

CREATE TABLE IF NOT EXISTS vigitel_dados (
    id                      SERIAL PRIMARY KEY,
    chave                   VARCHAR(50)  NOT NULL UNIQUE,  -- identificador único do entrevistado
    peso_kg                 NUMERIC(5,1),                  -- q9  | 777=não sabe, 888=não quis informar → NULL
    altura_cm               NUMERIC(5,1),                  -- q11 | 777=não sabe, 888=não quis informar → NULL
    idade_anos              SMALLINT,                      -- q6
    sexo                    VARCHAR(15),                   -- q7  | Masculino / Feminino
    freq_fruta              VARCHAR(30),                   -- q27 | frequência de consumo de fruta
    freq_refrigerante       VARCHAR(30),                   -- q29 | frequência de consumo de refrigerante
    freq_exercicio          VARCHAR(30),                   -- q42 | frequência de prática de exercício (≥1x/semana)
    alimento_natural        VARCHAR(5),                    -- r301_a | Sim / Não
    alimento_industrializado VARCHAR(5),                   -- r302_a | Sim / Não
    faixa_escolaridade      VARCHAR(20),                   -- fesc | 0-8 / 9-11 / 12+ anos
    percepcao_saude         VARCHAR(15),                   -- q74 | Muito bom / Bom / Regular / Ruim / Muito ruim
    estado_conjugal         VARCHAR(30)                    -- civil | Solteiro / Casado / União estável / etc.
);
