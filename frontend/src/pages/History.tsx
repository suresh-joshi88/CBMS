import { useState } from "react";

export default function History() {
  const [txs, setTxs] = useState([]);

  async function load() {
    const res = await fetch("/api/transactions");
    const data = await res.json();
    setTxs(data);
  }

  return (
    <div>
      <h2>Transaction History</h2>
      <button onClick={load}>Load</button>

      {txs.map((t: any) => (
        <div key={t.id} style={{ margin: 10 }}>
          #{t.id} — ₹{t.amount_rupees.toFixed(2)}
          <br />
          {t.from_account} → {t.to_account} ({t.status})
        </div>
      ))}
    </div>
  );
}
