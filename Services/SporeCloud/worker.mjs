import { exact, validInt, validSave, saveSchema } from "./schema.mjs";
import { tokenDigest } from "./sessions.mjs";

const routes = new Map([
  ["/v1/save/schema", "GET"],
  ["/v1/profile", "GET, PUT, DELETE"],
  ["/v1/save", "GET, PUT, DELETE"],
  ["/v1/events", "GET"]
]);
function reply(status, body, headers = {}) {
  return Response.json(body, {status, headers: {
    "Cache-Control": "private, no-store", "X-Content-Type-Options": "nosniff", ...headers
  }});
}
function error(status, code, headers) { return reply(status, {error: code}, headers); }

async function readBody(req) {
  if (req.headers.get("content-type")?.split(";")[0].trim().toLowerCase() !== "application/json")
    throw error(415, "expected_json");
  if (Number(req.headers.get("content-length")) > 4096) throw error(413, "too_large");
  if (!req.body) throw error(400, "bad_json");
  const reader = req.body.getReader();
  const buf = new Uint8Array(4096);
  let size = 0;
  while (true) {
    const {done, value} = await reader.read();
    if (done) break;
    if (size + value.byteLength > buf.length) {
      await reader.cancel();
      throw error(413, "too_large");
    }
    buf.set(value, size);
    size += value.byteLength;
  }
  try { return JSON.parse(new TextDecoder("utf-8", {fatal:true}).decode(buf.subarray(0, size))); }
  catch { throw error(400, "bad_json"); }
}

const authorizedId = "(SELECT profile_id FROM sessions WHERE digest=? AND expires_at>?)";
const denied = () => error(401, "unauthorized", {"WWW-Authenticate": "Bearer"});
const conflict = () => error(409, "refresh_required");

export async function handle(req, db, clock = () => Math.floor(Date.now()/1000)) {
  try {
    const {pathname} = new URL(req.url);
    const methods = routes.get(pathname);
    if (!methods) return error(404, "unknown_route");
    if (!methods.split(", ").includes(req.method)) return error(405, "method", {Allow: methods});
    if (pathname === "/v1/save/schema") return reply(200, saveSchema);

    const token = /^Bearer ([a-f0-9]{64})$/.exec(req.headers.get("authorization") ?? "")?.[1];
    if (!token) return denied();
    const digest = await tokenDigest(token);
    const now = clock();
    const profile = await db.prepare(
      "SELECT avatar, consent_at, revision FROM profiles WHERE id=" + authorizedId
    ).bind(digest, now).first();
    if (!profile) return denied();

    if (pathname === "/v1/events") {
      const {results} = await db.prepare(
        "SELECT id,title,starts_at,ends_at FROM live_events WHERE starts_at<=? AND ends_at>? ORDER BY starts_at,id LIMIT 50"
      ).bind(now, now).all();
      return reply(200, {now, events:results});
    }

    if (pathname === "/v1/profile") {
      if (req.method === "GET") return reply(200, {
        avatar:profile.avatar, cloudSync:profile.consent_at !== null, revision:profile.revision
      });
      if (req.method === "DELETE") {
        const {meta} = await db.prepare("DELETE FROM profiles WHERE id=" + authorizedId)
          .bind(digest, clock()).run();
        return meta.changes ? reply(200, {deleted:true}) : denied();
      }
      const input = await readBody(req);
      if (!exact(input, ["avatar","cloudSync","revision"]) || input.cloudSync !== true
          || !["courier","pip","luna"].includes(input.avatar) || !validInt(input.revision))
        return error(422, "invalid_profile");
      const at = clock();
      const {meta} = await db.prepare(
        "UPDATE profiles SET avatar=?, consent_at=COALESCE(consent_at, ?) WHERE id=" + authorizedId + " AND revision=?"
      ).bind(input.avatar, at, digest, at, input.revision).run();
      return meta.changes ? reply(200, input) : conflict();
    }

    if (profile.consent_at === null) return error(403, "opt_in_required");
    if (req.method === "GET") {
      const row = await db.prepare(
        "SELECT revision,save_json FROM profiles WHERE id=" + authorizedId + " AND consent_at IS NOT NULL"
      ).bind(digest, clock()).first();
      if (!row) return conflict();
      return reply(200, {revision:row.revision, save:JSON.parse(row.save_json)});
    }
    const purge = req.method === "DELETE";
    const input = await readBody(req);
    if (!exact(input, purge ? ["revision"] : ["revision","save"]) || !validInt(input.revision)
        || (!purge && !validSave(input.save))) return error(422, "invalid_save");
    if (input.revision === 2147483647) return error(409, "revision_limit");
    const {meta} = await db.prepare(
      "UPDATE profiles SET save_json=?, revision=revision+1, consent_at=CASE WHEN ?=1 THEN NULL ELSE consent_at END " +
      "WHERE id=" + authorizedId + " AND revision=? AND consent_at IS NOT NULL"
    ).bind(purge ? null : JSON.stringify(input.save), Number(purge), digest, clock(), input.revision).run();
    return meta.changes ? reply(200, {revision:input.revision+1, cloudSync:!purge}) : conflict();
  } catch (cause) {
    return cause instanceof Response ? cause : error(503, "unavailable");
  }
}

export default { fetch(request, env) { return handle(request, env.DB); } };
