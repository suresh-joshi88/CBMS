import { useState } from "react";

export default function Withdraw() {
  const [id, setId] = useState<number>(1);
  const [amount, setAmount] = useState<number>(0);
  const [msg, setMsg] = useState("");

  async function submit() {
    const res = await fetch("/api/withdraw", {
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
      <h2>Withdraw</h2>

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

      <button onClick={submit}>Withdraw</button>
      <pre>{msg}</pre>
    </div>
  );
}
