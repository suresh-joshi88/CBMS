// mock-server.cjs — simple mock backend for CBMS frontend demo
const fs = require('fs');
const path = require('path');
const express = require('express');
const bodyParser = require('body-parser');
const cors = require('cors');

const DB_FILE = path.join(__dirname, 'mock-db.json');
function readDB() {
  return JSON.parse(fs.readFileSync(DB_FILE, 'utf8'));
}
function writeDB(obj) {
  fs.writeFileSync(DB_FILE, JSON.stringify(obj, null, 2), 'utf8');
}

const app = express();
app.use(cors());
app.use(bodyParser.json());

// ✅ Root route (to fix "Cannot GET /")
app.get('/', (req, res) => {
  res.send('<h2>✅ CBMS Mock Server Running</h2><p>Use <a href="/api/accounts">/api/accounts</a> or <a href="/api/health">/api/health</a></p>');
});

// health check
app.get('/api/health', (req, res) => res.json({ ok: true }));

// get accounts
app.get('/api/accounts', (req, res) => {
  const db = readDB();
  res.json(db.accounts);
});

// get transactions
app.get('/api/transactions', (req, res) => {
  const db = readDB();
  res.json(db.transactions);
});

// perform transfer
app.post('/api/transfer', (req, res) => {
  try {
    const { from, to, amount_paise } = req.body;
    const db = readDB();
    const aFrom = db.accounts.find(a => a.id === Number(from));
    const aTo   = db.accounts.find(a => a.id === Number(to));

    if (!aFrom || !aTo) return res.status(404).json({ success: false, error: 'account not found' });
    if (aFrom.balance_paise < amount_paise) return res.status(400).json({ success: false, error: 'insufficient funds' });

    aFrom.balance_paise -= amount_paise;
    aTo.balance_paise += amount_paise;

    const txn = {
      id: db.transactions.length + 1,
      from_account: aFrom.id,
      to_account: aTo.id,
      amount_paise,
      txn_type: 'TRANSFER',
      status: 'COMPLETED',
      created_at: new Date().toISOString()
    };
    db.transactions.push(txn);
    writeDB(db);

    res.json({ success: true, txn });
  } catch (err) {
    console.error(err);
    res.status(500).json({ success: false, error: 'server error' });
  }
});

const PORT = 8080;
app.listen(PORT, () => console.log(`✅ Mock CBMS server running on http://localhost:${PORT}`));
