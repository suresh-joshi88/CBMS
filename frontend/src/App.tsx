import { useState } from "react";
import Dashboard from "./pages/Dashboard";
import Transfer from "./pages/Transfer";

export default function App() {
  const [page, setPage] = useState<"dashboard" | "transfer">("dashboard");
  return (
    <div className="min-h-screen">
      <header className="bg-white shadow">
        <div className="max-w-4xl mx-auto px-4 py-4 flex items-center justify-between">
          <h1 className="text-lg font-semibold">CBMS - Demo Frontend</h1>
          <nav className="space-x-3">
            <button className="px-3 py-1 rounded hover:bg-gray-100" onClick={() => setPage("dashboard")}>Dashboard</button>
            <button className="px-3 py-1 rounded hover:bg-gray-100" onClick={() => setPage("transfer")}>Transfer</button>
          </nav>
        </div>
      </header>

      <main className="max-w-4xl mx-auto p-4">
        {page === "dashboard" ? <Dashboard /> : <Transfer />}
      </main>
    </div>
  );
}
