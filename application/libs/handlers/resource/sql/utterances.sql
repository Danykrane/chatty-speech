-- What people said in a recording, in the order they said it.
CREATE TABLE IF NOT EXISTS utterances(
    row_id       INTEGER PRIMARY KEY,
    recording_id INTEGER NOT NULL REFERENCES recordings(row_id) ON DELETE CASCADE,
    start_s      REAL NOT NULL,
    end_s        REAL NOT NULL,
    text         TEXT NOT NULL
);
