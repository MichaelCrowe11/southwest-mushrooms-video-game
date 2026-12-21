-- UTC epoch seconds. No login identifiers, raw credentials or payment data.
CREATE TABLE profiles (
  id TEXT PRIMARY KEY NOT NULL,
  avatar TEXT NOT NULL DEFAULT 'courier' CHECK (avatar IN ('courier','pip','luna')),
  consent_at INTEGER,
  revision INTEGER NOT NULL DEFAULT 0 CHECK (revision BETWEEN 0 AND 2147483647),
  save_json TEXT CHECK (save_json IS NULL OR
    (consent_at IS NOT NULL AND json_valid(save_json) AND length(save_json) <= 4096))
) STRICT;

CREATE TABLE sessions (
  digest TEXT PRIMARY KEY NOT NULL,
  profile_id TEXT NOT NULL REFERENCES profiles(id) ON DELETE CASCADE,
  expires_at INTEGER NOT NULL
) STRICT;
CREATE INDEX sessions_profile ON sessions(profile_id);
CREATE INDEX sessions_expiry ON sessions(expires_at);

CREATE TABLE live_events (
  id TEXT PRIMARY KEY NOT NULL CHECK (length(id) BETWEEN 1 AND 64),
  title TEXT NOT NULL CHECK (length(title) BETWEEN 1 AND 120),
  starts_at INTEGER NOT NULL,
  ends_at INTEGER NOT NULL CHECK (ends_at > starts_at)
) STRICT;
CREATE INDEX live_events_window ON live_events(ends_at, starts_at);
