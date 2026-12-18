-- One row per recording the robot has listened to.
CREATE TABLE IF NOT EXISTS recordings(
    row_id INTEGER PRIMARY KEY,
    path   TEXT NOT NULL UNIQUE
);
