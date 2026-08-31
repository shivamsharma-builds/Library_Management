-- Library Management database recreation
-- Generated from the uploaded Library Management project.
-- IMPORTANT: This script DESTROYS and recreates the application data.

CREATE DATABASE IF NOT EXISTS DIATM_LIB
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE DIATM_LIB;

SET FOREIGN_KEY_CHECKS = 0;

DROP VIEW IF EXISTS available;
DROP TABLE IF EXISTS return_book;
DROP TABLE IF EXISTS checkout;
DROP TABLE IF EXISTS books;
DROP TABLE IF EXISTS administration;

SET FOREIGN_KEY_CHECKS = 1;

-- Run this file while connected to the Aiven database configured in DB_NAME.
-- Example: mysql ... defaultdb < sql/schema.sql

CREATE TABLE IF NOT EXISTS administration (
  T_ID VARCHAR(20) PRIMARY KEY,
  NAME VARCHAR(120) NOT NULL,
  EMAIL VARCHAR(190) NOT NULL UNIQUE,
  PASSWORD VARCHAR(255) NOT NULL
);

CREATE TABLE IF NOT EXISTS books (
  Book_id VARCHAR(20) PRIMARY KEY,
  Name VARCHAR(255) NOT NULL,
  Author VARCHAR(160) NOT NULL,
  ISBN VARCHAR(32) NOT NULL UNIQUE
);

CREATE TABLE IF NOT EXISTS checkout (
  ID BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  Book_name VARCHAR(255) NOT NULL,
  User_ID VARCHAR(64) NOT NULL,
  Due_Date DATE NOT NULL,
  Checked_Out_At TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS return_book (
  T_ID BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,
  Book_name VARCHAR(255) NOT NULL,
  User_ID VARCHAR(64) NOT NULL,
  Returned_At TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE OR REPLACE VIEW available AS
SELECT b.Book_id, b.Name, b.Author, b.ISBN
FROM books b
WHERE NOT EXISTS (
  SELECT 1 FROM checkout c
  WHERE c.Book_name = b.Name
);

-- Demo administrator. Change this password before production use.
INSERT INTO administration (T_ID, NAME, EMAIL, PASSWORD)
VALUES ('T001', 'Library Admin', 'admin@example.com', 'admin123')
ON DUPLICATE KEY UPDATE NAME = VALUES(NAME);

-- Verify the recreated database.
SELECT 'administration' AS table_name, COUNT(*) AS row_count FROM administration
UNION ALL
SELECT 'books', COUNT(*) FROM books
UNION ALL
SELECT 'checkout', COUNT(*) FROM checkout
UNION ALL
SELECT 'return_book', COUNT(*) FROM return_book;

