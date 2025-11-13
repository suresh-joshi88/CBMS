-- cbms.sql
-- Reset and create the CBMS schema + tables + demo data
-- Save as backend/sql/cbms.sql

DROP DATABASE IF EXISTS cbms;
CREATE DATABASE cbms CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;
USE cbms;

-- USERS
CREATE TABLE IF NOT EXISTS users (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(100) NOT NULL,
  email VARCHAR(150) UNIQUE,
  password_hash VARCHAR(255),
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- ACCOUNTS
CREATE TABLE IF NOT EXISTS accounts (
  id INT AUTO_INCREMENT PRIMARY KEY,
  user_id INT NOT NULL,
  type ENUM('SAVINGS','CURRENT') DEFAULT 'SAVINGS',
  balance_paise BIGINT NOT NULL DEFAULT 0, -- store smallest currency unit (paise)
  interest_rate DOUBLE DEFAULT 0.0,
  opened_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  CONSTRAINT fk_accounts_user FOREIGN KEY (user_id)
    REFERENCES users(id) ON DELETE CASCADE
);

-- TRANSACTIONS
CREATE TABLE IF NOT EXISTS transactions (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  from_account INT NULL,
  to_account INT NULL,
  amount_paise BIGINT NOT NULL,
  txn_type ENUM('DEPOSIT','WITHDRAW','TRANSFER') NOT NULL,
  status ENUM('PENDING','COMPLETED','FAILED') DEFAULT 'PENDING',
  created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
  CONSTRAINT fk_tx_from FOREIGN KEY (from_account) REFERENCES accounts(id) ON DELETE SET NULL,
  CONSTRAINT fk_tx_to   FOREIGN KEY (to_account)   REFERENCES accounts(id) ON DELETE SET NULL
);

-- DEMO DATA (safe inserts: don't duplicate on re-run)
INSERT INTO users (name, email, password_hash)
SELECT 'Alice','alice@example.com','x'
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM users WHERE email = 'alice@example.com');

INSERT INTO users (name, email, password_hash)
SELECT 'Bob','bob@example.com','x'
FROM DUAL
WHERE NOT EXISTS (SELECT 1 FROM users WHERE email = 'bob@example.com');

-- Insert accounts (only if not present for that user)
INSERT INTO accounts (user_id, type, balance_paise, interest_rate)
SELECT u.id, 'SAVINGS', 100000, 0.03
FROM users u
WHERE u.email = 'alice@example.com'
  AND NOT EXISTS (SELECT 1 FROM accounts a WHERE a.user_id = u.id);

INSERT INTO accounts (user_id, type, balance_paise, interest_rate)
SELECT u.id, 'SAVINGS', 100000, 0.03
FROM users u
WHERE u.email = 'bob@example.com'
  AND NOT EXISTS (SELECT 1 FROM accounts a WHERE a.user_id = u.id);

-- Insert one sample transfer (if not already present)
INSERT INTO transactions (from_account, to_account, amount_paise, txn_type, status)
SELECT a1.id, a2.id, 10000, 'TRANSFER', 'COMPLETED'
FROM accounts a1
JOIN accounts a2 ON a1.user_id <> a2.user_id
WHERE NOT EXISTS (
  SELECT 1 FROM transactions t
  WHERE t.from_account = a1.id AND t.to_account = a2.id AND t.amount_paise = 10000
)
LIMIT 1;
