import { useState } from "react";
import Transfer from "./pages/Transfer.tsx";
import Deposit from "./pages/Deposit.tsx";
import Withdraw from "./pages/Withdraw.tsx";
import History from "./pages/History.tsx";

export default function App() {
  const [page, setPage] = useState("dashboard");

  return (
    <div style={{ padding: 20, fontFamily: "Arial" }}>
      <h1>CBMS Banking System</h1>

      {/* Navigation */}
      <button onClick={() => setPage("dashboard")}>Dashboard</button>
      <button onClick={() => setPage("transfer")}>Transfer</button>
      <button onClick={() => setPage("deposit")}>Deposit</button>
      <button onClick={() => setPage("withdraw")}>Withdraw</button>
      <button onClick={() => setPage("history")}>History</button>

      <hr />

      {page === "dashboard" && <Dashboard />}
      {page === "transfer" && <Transfer />}
      {page === "deposit" && <Deposit />}
      {page === "withdraw" && <Withdraw />}
      {page === "history" && <History />}
    </div>
  );
}

function Dashboard() {
  const [accounts, setAccounts] = useState([]);

  async function load() {
    const res = await fetch("/api/accounts");
    const data = await res.json();
    setAccounts(data);
  }

  return (
    <div>
      <h2>Dashboard</h2>
      <button onClick={load}>Load Accounts</button>

      {accounts.map((a: any) => (
        <div key={a.id} style={{ margin: 10 }}>
          <b>Account {a.id}</b> — ₹{a.balance_rupees.toFixed(2)}
        </div>
      ))}
    </div>
  );
}
