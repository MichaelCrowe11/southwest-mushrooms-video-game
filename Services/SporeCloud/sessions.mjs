const hex = bytes => Array.from(bytes, n => n.toString(16).padStart(2, "0")).join("");

export async function tokenDigest(token) {
  return hex(new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(token))));
}

// Trusted issuer only. Caller must verify identity and map it to an opaque profile id.
// Intentionally never routed through the Worker.
export async function issueSession(db, profileId, now = Math.floor(Date.now() / 1000)) {
  if (typeof profileId !== "string" || !/^[0-9a-f]{8}-(?:[0-9a-f]{4}-){3}[0-9a-f]{12}$/.test(profileId)) throw new TypeError("Expected opaque profile UUID");
  const token = hex(crypto.getRandomValues(new Uint8Array(32)));
  await db.prepare("INSERT INTO profiles (id) VALUES (?) ON CONFLICT (id) DO NOTHING")
    .bind(profileId).run();
  await db.prepare("INSERT INTO sessions (digest, profile_id, expires_at) VALUES (?, ?, ?)")
    .bind(await tokenDigest(token), profileId, now + 3600).run();
  return token;
}
