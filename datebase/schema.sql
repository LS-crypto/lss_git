-- 篮球计分器 Web 系统数据库
CREATE DATABASE IF NOT EXISTS basketball_score
  DEFAULT CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE basketball_score;

CREATE TABLE IF NOT EXISTS matches (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  team_a_name VARCHAR(64) NOT NULL DEFAULT 'HOME',
  team_b_name VARCHAR(64) NOT NULL DEFAULT 'AWAY',
  status ENUM('active', 'completed', 'aborted') NOT NULL DEFAULT 'active',
  started_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  ended_at DATETIME NULL,
  final_a_score INT NOT NULL DEFAULT 0,
  final_b_score INT NOT NULL DEFAULT 0,
  final_a_foul INT NOT NULL DEFAULT 0,
  final_b_foul INT NOT NULL DEFAULT 0,
  INDEX idx_matches_status (status),
  INDEX idx_matches_started (started_at)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS match_events (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  match_id BIGINT NOT NULL,
  event_type ENUM(
    'match_start', 'match_pause', 'match_resume', 'match_end',
    'score_a', 'score_b', 'foul_a', 'foul_b', 'time_warning'
  ) NOT NULL,
  a_score INT NOT NULL DEFAULT 0,
  b_score INT NOT NULL DEFAULT 0,
  a_foul INT NOT NULL DEFAULT 0,
  b_foul INT NOT NULL DEFAULT 0,
  time_remaining INT NOT NULL DEFAULT 0,
  attack_time INT NOT NULL DEFAULT 0,
  game_state TINYINT NOT NULL DEFAULT 0,
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  CONSTRAINT fk_events_match FOREIGN KEY (match_id) REFERENCES matches(id) ON DELETE CASCADE,
  INDEX idx_events_match (match_id),
  INDEX idx_events_created (created_at)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS device_status (
  id INT AUTO_INCREMENT PRIMARY KEY,
  serial_port VARCHAR(32) NOT NULL DEFAULT '',
  is_connected TINYINT(1) NOT NULL DEFAULT 0,
  last_heartbeat DATETIME NULL,
  updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
) ENGINE=InnoDB;

INSERT INTO device_status (serial_port, is_connected) VALUES ('', 0);

CREATE TABLE IF NOT EXISTS match_commentaries (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  match_id BIGINT NOT NULL,
  event_id BIGINT NULL,
  event_type VARCHAR(32) NULL,
  content TEXT NOT NULL,
  status ENUM('pending', 'done', 'failed') NOT NULL DEFAULT 'pending',
  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  updated_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
  CONSTRAINT fk_commentary_match FOREIGN KEY (match_id) REFERENCES matches(id) ON DELETE CASCADE,
  CONSTRAINT fk_commentary_event FOREIGN KEY (event_id) REFERENCES match_events(id) ON DELETE SET NULL,
  INDEX idx_commentary_match (match_id)
) ENGINE=InnoDB;
