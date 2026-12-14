export type Point = [number, number];
export type Airport = { name: string; code: string; lat: number; lon: number };
export type RecordRow = Airport & {
  icao: string;
  english: string;
  city: string;
  country: string;
  outbound: number;
};
export type Leg = {
  id: string;
  from: Airport;
  to: Airport;
  minutes: number;
  km: number;
  track: Point[];
  bound: number;
  peak: number;
  critical: Point;
  nearest: Airport;
};
export type Trip = {
  network: string;
  found: boolean;
  reachable: boolean;
  legs: Leg[];
  minutes: number;
  km: number;
  stops: number;
  etops: number;
  excludedByCoverage: boolean;
  directKm: number;
};
export const duration = (n: number) =>
  (n >= 60 ? Math.floor(n / 60) + " 小时 " : "") + (n % 60) + " 分";
export async function get<T>(
  path: string,
  args: Record<string, string | number> = {},
): Promise<T> {
  const url = new URL("/api/" + path, location.origin);
  for (const [key, v] of Object.entries(args))
    url.searchParams.set(key, String(v));
  const response = await fetch(url, { headers: { "X-Flight-Client": "web" } });
  const data = await response.json();
  if (!response.ok) throw Error(data.error || "查询失败");
  return data;
}
export const airports = async (q: string) =>
  (await get<{ items: RecordRow[] }>("airports", { q })).items;
