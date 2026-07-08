PRAGMA journal_mode = WAL;
PRAGMA synchronous = NORMAL;
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS users (
		user_id TEXT PRIMARY KEY,
		username TEXT UNIQUE NOT NULL,
		password_hash TEXT NOT NULL,
		created_at TEXT DEFAULT CURRENT_TIMESTAMP);

CREATE TABLE IF NOT EXISTS worlds (
		world_id TEXT PRIMARY KEY,
		owner_id TEXT NOT NULL,
		world_name TEXT NOT NULL,
		service_url TEXT NOT NULL,
		is_external INTEGER DEFAULT 1,
		created_at TEXT DEFAULT CURRENT_TIMESTAMP,

		FOREIGN KEY(owner_id) REFERENCES users(user_id) ON DELETE CASCADE);

CREATE INDEX IF NOT EXISTS idx_worlds_owner ON worlds(owner_id);
