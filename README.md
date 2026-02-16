# Financial management Application

A C++ backend service for managing accounts and transaction workflows over HTTP, with PostgreSQL persistence and Dockerized local development.

## Overview
This project provides a small ledger service that supports account creation, authentication, deposits, withdrawals, and account lookups. It uses a layered structure so API handling, business rules, and persistence are separated and easier to extend.

## Features
- REST-style endpoints:
  - `GET /healthz`
  - `POST /accounts`
  - `POST /auth`
  - `GET /accounts/{id}`
  - `POST /transactions/deposit`
  - `POST /transactions/withdraw`
- Business rules:
  - Insufficient-funds checks
  - Checking-account rent guardrail (`force=true` required when withdrawal drops below rent threshold)
- Persistence:
  - PostgreSQL `accounts` table (auto-created on startup)
  - File fallback via `files/ledger_accounts.csv`
  - Transaction audit log in `histories/ledger_transactions.log`

## Architecture
- API layer: `/Users/narani/Downloads/FinancialManagement-master/src/service_main.cpp`
- Service layer: `/Users/narani/Downloads/FinancialManagement-master/src/LedgerService.cpp`
- Repository layer:
  - `/Users/narani/Downloads/FinancialManagement-master/src/PostgresAccountRepository.cpp`
  - `/Users/narani/Downloads/FinancialManagement-master/src/FileAccountRepository.cpp`
- Data model: `/Users/narani/Downloads/FinancialManagement-master/header/LedgerModels.hpp`

## Tech Stack
- C++11
- CMake
- PostgreSQL (`libpq`)
- Docker + Docker Compose
- GoogleTest

## Run with Docker
```bash
docker compose up --build
```

Default compose settings:
- API: `http://localhost:8080`
- Backend: `STORAGE_BACKEND=postgres`
- PostgreSQL: `localhost:5432`

## Quick API Check
```bash
curl -s http://localhost:8080/healthz

curl -s -X POST http://localhost:8080/accounts \
  -H 'Content-Type: application/json' \
  -d '{"type":"checking","password":"pw123","initial_balance":1000,"monthly_home_rent":600}'

curl -s -X POST http://localhost:8080/transactions/deposit \
  -H 'Content-Type: application/json' \
  -d '{"id":1,"amount":150}'

curl -s -X POST http://localhost:8080/transactions/withdraw \
  -H 'Content-Type: application/json' \
  -d '{"id":1,"amount":500,"force":true}'
```
