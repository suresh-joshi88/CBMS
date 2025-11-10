const API_BASE = "/api"; // Vite proxy will forward /api to backend in dev

export async function postJSON<T>(path: string, body: any): Promise<T> {
  const res = await fetch(`${API_BASE}${path}`, {
    method: "POST",
    headers: { "Content-Type": "application/json", "Authorization": `Bearer ${localStorage.getItem("token") || ""}` },
    body: JSON.stringify(body),
  });
  if (!res.ok) throw new Error(await res.text());
  return res.json();
}

export async function getJSON<T>(path: string): Promise<T> {
  const res = await fetch(`${API_BASE}${path}`, {
    headers: { "Authorization": `Bearer ${localStorage.getItem("token") || ""}` }
  });
  if (!res.ok) throw new Error(await res.text());
  return res.json();
}
