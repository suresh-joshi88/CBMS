import { useState } from "react";

export default function Transfer() {
  const [from, setFrom] = useState<number>(1);
  const [to, setTo] = useState<number>(2);
  const [amount, setAmount] = useState<number>(0);
  const [msg, setMsg] = useState("");

  async function submit() {
    const res = await fetch("/api/transfer", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        from,
        to,
        amount_paise: amount * 100,
      }),
    });
    setMsg(JSON.stringify(await res.json()));
  }

  return (
    <div>
      <h2>Transfer Money</h2>

      <input
        type="number"
        value={from}
        onChange={(e) => setFrom(Number(e.target.value))}
        placeholder="From Account ID"
      />

      <input
        type="number"
        value={to}
        onChange={(e) => setTo(Number(e.target.value))}
        placeholder="To Account ID"
      />

      <input
        type="number"
        value={amount}
        onChange={(e) => setAmount(Number(e.target.value))}
        placeholder="₹ Amount"
      />

      <button onClick={submit}>Transfer</button>
      <pre>{msg}</pre>
    </div>
  );
}
