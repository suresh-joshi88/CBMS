import React, { useEffect, useState } from "react";
import { postJSON, getJSON } from "../api/client";

type Account = { id: number; type: string; balance_paise: number; balance_rupees?: number };

export default function Transfer() {
  const [accounts, setAccounts] = useState<Account[]>([]);
  const [from, setFrom] = useState<number | "">("");
  const [to, setTo] = useState<number | "">("");
  const [amount, setAmount] = useState<number | "">("");
  const [msg, setMsg] = useState<string | null>(null);

  useEffect(() => {
    getJSON<Account[]>("/accounts")
      .then(list => {
        const mapped = list.map(a => ({ ...a, balance_rupees: (a.balance_paise || 0) / 100.0 }));
        setAccounts(mapped);
      })
      .catch(e => setMsg(String(e)));
  }, []);

  async function submit(e: React.FormEvent) {
    e.preventDefault();
    setMsg(null);
    if (!from || !to || !amount) { setMsg("Please fill all fields"); return; }
    try {
      const res = await postJSON<any>("/transfer", { from: Number(from), to: Number(to), amount_paise: Math.round(Number(amount) * 100) });
      if (res?.success) {
        setMsg("Transfer success: " + (res.txnId ?? ""));
        const upd = await getJSON<Account[]>("/accounts");
        setAccounts(upd.map(a => ({ ...a, balance_rupees: (a.balance_paise || 0) / 100.0 })));
      } else {
        setMsg("Error: " + (res?.error ?? "unknown"));
      }
    } catch (err: any) {
      setMsg(err.message || String(err));
    }
  }

  return (
    <div className="max-w-md">
      <h2 className="text-xl font-semibold mb-4">Transfer Money</h2>
      <form onSubmit={submit} className="space-y-3">
        <select className="w-full p-2 border rounded" value={from} onChange={e => setFrom(e.target.value === "" ? "" : Number(e.target.value))}>
          <option value="">From account</option>
          {accounts.map(a => <option key={a.id} value={a.id}>{a.id} • {a.type} • ₹{(a.balance_rupees ?? 0).toFixed(2)}</option>)}
        </select>

        <select className="w-full p-2 border rounded" value={to} onChange={e => setTo(e.target.value === "" ? "" : Number(e.target.value))}>
          <option value="">To account</option>
          {accounts.map(a => <option key={a.id} value={a.id}>{a.id} • {a.type} • ₹{(a.balance_rupees ?? 0).toFixed(2)}</option>)}
        </select>

        <input className="w-full p-2 border rounded" placeholder="Amount in ₹" value={amount} onChange={e => setAmount(e.target.value === "" ? "" : Number(e.target.value))} />

        <button type="submit" className="w-full p-2 bg-blue-600 text-white rounded">Transfer</button>
      </form>

      {msg && <div className="mt-3 text-sm text-red-600">{msg}</div>}
    </div>
  );
}
