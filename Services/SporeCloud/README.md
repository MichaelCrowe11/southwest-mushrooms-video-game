# Spore Run cloud prototype

Local Workers module for Crowe Logic Studios. Node 24 can run the suite from this directory with `node --test worker.test.mjs`. Each test applies the real D1 migration to a fresh in-memory SQLite database through a small D1 adapter. This does not exercise the Workers runtime or a remote D1 instance. The Wrangler binding has a dummy ID. There are no live credentials, public registrations or deployed services here.

## Client contract

Send an opaque bearer session in the Authorization header. The schema is public. Use JSON bodies up to 4096 bytes, including for the save deletion request. Responses are private and uncached.

| Request | Behavior |
| --- | --- |
| GET /v1/profile | Read avatar, cloudSync and revision. Sync defaults to false. |
| PUT /v1/profile | Send `{"avatar":"pip","cloudSync":true,"revision":0}` after explicit consent, using the current revision. Avatar options are courier, pip and luna. |
| GET /v1/save/schema | Read the exact save object schema. Unknown keys, including purchases, are rejected. |
| GET /v1/save | Read revision and save. A null save means no cloud progress yet. |
| PUT /v1/save | Send the revision last read and the complete save shown below. Success increments the revision. |
| DELETE /v1/save | Send `{"revision":1}` with the current revision. Clears progress and consent and increments the revision. |
| DELETE /v1/profile | Erase the profile, save and all linked sessions. |
| GET /v1/events | Read server time and up to 50 active events, ordered by start time and ID. |

```json
{
  "revision": 0,
  "save": {
    "stage": 0, "endings": 0, "refugeBits": 0, "whisperBits": 0,
    "regionBits": 0, "skillBits": 0, "storyBits": 0, "needsDuel": false
  }
}
```

All numeric save fields accept integers from 0 through 2147483647. Progress is client supplied. Never use it to authorize purchases, competitive rewards or entitlements. On 409 keep the local save, fetch the latest profile and cloud state, and let the player resolve divergent progress. Never silently retry a stale write. On 403 keep play local until explicit opt-in. On 401 renew authentication. Profile avatar changes alone do not advance the save revision.

## Integration still required

- A trusted server must verify the player's identity and map it to a stable opaque UUID before calling `issueSession(db, profileId)` in sessions.mjs. Never take that UUID from a game client. The returned random bearer lasts one hour. Only its digest is stored. Use TLS and platform credential storage. Provisioning has no HTTP endpoint here.
- Connect the game client and consent UI. Keep offline saves intact. No telemetry is collected by this code. Configure provider logging, session cleanup, retention and deletion of any external identity mapping separately.
- Schedule events through trusted D1 writes to live_events. Each row holds id, title, starts_at and ends_at in UTC epoch seconds. Start is inclusive and end exclusive. Events are filtered on read. No timer, seed schedule or reward grant runs automatically.
- Before any release, test in a private Workers staging environment with a real D1 binding, access controls and rate limits. Verify cross-device conflicts, session renewal and account erasure there.
