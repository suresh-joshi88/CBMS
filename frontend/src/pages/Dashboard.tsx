import React, { useEffect, useState } from "react";
import { getJSON } from "../api/client";

type Account = { id: number; type: string; balance_paise: number; balance_rupees?: number };

export default function Dashboard() {
  const [accounts, setAccounts] = useState<Account[]>([]);
  const [err, setErr] = useState<string | null>(null);

  useEffect(() => {
    getJSON<Account[]>("/accounts")
      .then((list) => {
        // convert paise to rupees for display
        const mapped = list.map(a => ({ ...a, balance_rupees: (a.balance_paise || 0) / 100.0 }));
        setAccounts(mapped);
      })
      .catch(e => setErr(String(e)));
  }, []);

  return (
    <div>
      <h2 className="text-xl font-semibold mb-4">Accounts</h2>
      {err && <div className="text-red-600 mb-2">{err}</div>}
      <div className="grid grid-cols-1 md:grid-cols-2 gap-4">
        {accounts.map(a => (
          <div key={a.id} className="p-4 bg-white border rounded shadow-sm">
            <div className="text-sm text-gray-500">Account #{a.id}</div>
            <div className="font-bold text-2xl">₹{(a.balance_rupees ?? 0).toFixed(2)}</div>
            <div className="text-sm text-gray-600">{a.type}</div>
          </div>
        ))}
      </div>
    </div>
  );
}
