STUDENT MANAGEMENT SYSTEM - CONNECTED C++ BACKEND
CS120 Programming Fundamentals Project

FILES
-----
server.cpp    C++ backend server. It performs the real student operations.
index.html    Website dashboard.
style.css     Dark-blue dashboard design.
script.js     Sends browser requests to the C++ server.
students.txt  Data file. The C++ server creates it automatically if needed.

REQUIREMENTS (WINDOWS)
----------------------
1. Install a C++ compiler such as MinGW-w64 (g++).
2. Make sure g++ is available in Command Prompt.
3. Keep all project files in the same folder.

HOW TO COMPILE
--------------
Open Command Prompt in this project folder and run:

    g++ -std=c++17 server.cpp -o server.exe -lws2_32

The -lws2_32 option links Windows networking support.

HOW TO START
------------
1. Double-click server.exe OR run server.exe from Command Prompt.
2. Keep the black server window open.
3. Open this address in Chrome or Edge:

    http://localhost:8080

IMPORTANT: Do NOT open index.html by double-clicking it for the connected version.
Open http://localhost:8080 so the browser and C++ backend use the same server.

FEATURES
--------
- Add student records
- Display all student records
- Search by student ID
- Update student details and marks
- Delete student records
- Calculate grades and pass/fail
- Dashboard statistics
- Save records permanently in students.txt

HOW IT WORKS
------------
The browser loads HTML and CSS from the C++ server.
JavaScript uses fetch() to send HTTP requests to the C++ server.
The C++ server validates and processes the student data, then saves it to
students.txt. The browser reloads the records from the C++ API.

TROUBLESHOOTING
---------------
- If g++ is not recognized, install MinGW-w64 and add its bin folder to PATH.
- If port 8080 is already in use, close the other program using it.
- Keep server.exe running while the website is open.
- If you add/change source code, compile server.cpp again.
- students.txt is created in the same folder as server.exe/current working folder.

IMPORTANT PROJECT NOTES
-----------------------
This starter backend uses a small hand-written HTTP and JSON handler so that
no external C++ libraries need to be installed. It is intended for a local
class project demonstration, not for deployment on the public internet.
It accepts simple JSON text fields; avoid entering the | character in names,
IDs, or departments because that character is used as the data-file separator.

For a group project, every member should understand the functions, HTTP routes,
validation, file storage and JavaScript fetch calls. Declare significant AI
assistance in the report as required by the course guidelines.
