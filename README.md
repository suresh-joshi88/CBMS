# CBMS

Concurrent Banking Management System (CBMS)

**Tech stack (recommended)**:
- Backend: C++ (Drogon)
- Frontend: React
- Relational DB: MySQL
- NoSQL (audit): MongoDB
- Build: CMake + vcpkg
- Container: Docker Compose

## Project structure
- backend/   â€” C++ backend project
- frontend/  â€” React frontend app
- db/        â€” SQL schema / seed
- docs/      â€” UML & ER diagrams
- tests/     â€” unit tests (GoogleTest)

## Quick start (local)
1. Install prerequisites (CMake, vcpkg, MySQL, MongoDB, Node.js)
2. Import db/init.sql into MySQL
3. Build backend with CMake (use vcpkg toolchain)
4. Start frontend (
pm install then 
pm start)
5. Use provided API to create users/accounts and perform transfers

(See docs/ for UML and ER diagrams)
