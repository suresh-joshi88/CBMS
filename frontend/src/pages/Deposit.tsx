import { useState } from "react";

export default function Deposit() {
  const [id, setId] = useState<number>(1);
  const [amount, setAmount] = useState<number>(0);
  const [msg, setMsg] = useState("");

  async function submit() {
    const res = await fetch("/api/deposit", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        account_id: id,
        amount_paise: amount * 100,
      }),
    });
    setMsg(JSON.stringify(await res.json()));
  }

  return (
    <div>
      <h2>Deposit</h2>

      <input
        type="number"
        value={id}
        onChange={(e) => setId(Number(e.target.value))}
        placeholder="Account ID"
      />

      <input
        type="number"
        value={amount}
        onChange={(e) => setAmount(Number(e.target.value))}
        placeholder="₹ Amount"
      />

      <button onClick={submit}>Deposit</button>
      <pre>{msg}</pre>
    </div>
  );
}
