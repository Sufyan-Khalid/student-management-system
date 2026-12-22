#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdlib>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "Ws2_32.lib")
    using socket_t = SOCKET;
    const socket_t INVALID_SOCKET_VALUE = INVALID_SOCKET;
    void closeSocket(socket_t s) { closesocket(s); }
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    using socket_t = int;
    const socket_t INVALID_SOCKET_VALUE = -1;
    void closeSocket(socket_t s) { close(s); }
#endif

using namespace std;

const int PORT = 8080;
const string DATA_FILE = "students.txt";

struct Student {
    string name;
    string id;
    string department;
    double marks;
};

vector<Student> students;

// ---------- Small helper functions ----------
string trim(const string& value) {
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

string jsonEscape(const string& value) {
    string out;
    for (char c : value) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (static_cast<unsigned char>(c) >= 32) out += c;
    }
    return out;
}

// Reads a simple JSON string property, for example "name":"Ali".
string getJsonString(const string& body, const string& key) {
    string pattern = "\"" + key + "\"";
    size_t pos = body.find(pattern);
    if (pos == string::npos) return "";
    pos = body.find(':', pos + pattern.size());
    if (pos == string::npos) return "";
    pos = body.find('"', pos + 1);
    if (pos == string::npos) return "";

    string value;
    for (size_t i = pos + 1; i < body.size(); i++) {
        if (body[i] == '\\' && i + 1 < body.size()) {
            char next = body[++i];
            if (next == 'n') value += '\n';
            else if (next == 't') value += '\t';
            else value += next;
        } else if (body[i] == '"') {
            return value;
        } else {
            value += body[i];
        }
    }
    return "";
}

double getJsonNumber(const string& body, const string& key, bool& valid) {
    valid = false;
    string pattern = "\"" + key + "\"";
    size_t pos = body.find(pattern);
    if (pos == string::npos) return 0;
    pos = body.find(':', pos + pattern.size());
    if (pos == string::npos) return 0;
    pos++;
    while (pos < body.size() && isspace(static_cast<unsigned char>(body[pos]))) pos++;

    try {
        size_t used = 0;
        double number = stod(body.substr(pos), &used);
        valid = (used > 0);
        return number;
    } catch (...) {
        return 0;
    }
}

string gradeFor(double marks) {
    if (marks >= 90) return "A+";
    if (marks >= 80) return "A";
    if (marks >= 70) return "B";
    if (marks >= 60) return "C";
    if (marks >= 50) return "D";
    return "F";
}

int findStudent(const string& id) {
    for (int i = 0; i < static_cast<int>(students.size()); i++) {
        if (students[i].id == id) return i;
    }
    return -1;
}

bool safeField(const string& value) {
    return value.find('|') == string::npos &&
           value.find('\n') == string::npos &&
           value.find('\r') == string::npos;
}

// ---------- File storage ----------
void loadStudents() {
    ifstream file(DATA_FILE);
    if (!file) return;

    Student s;
    string marksText;
    while (getline(file, s.id, '|')) {
        if (!getline(file, s.name, '|')) break;
        if (!getline(file, s.department, '|')) break;
        if (!getline(file, marksText)) break;
        try {
            s.marks = stod(marksText);
            students.push_back(s);
        } catch (...) {
            // Ignore a damaged data row.
        }
    }
}

void saveStudents() {
    ofstream file(DATA_FILE);
    for (const Student& s : students) {
        file << s.id << '|'
             << s.name << '|'
             << s.department << '|'
             << s.marks << '\n';
    }
}

// ---------- HTTP response and file serving ----------
string makeResponse(int status, const string& statusText,
                    const string& contentType, const string& body) {
    ostringstream response;
    response << "HTTP/1.1 " << status << " " << statusText << "\r\n";
    response << "Content-Type: " << contentType << "; charset=utf-8\r\n";
    response << "Content-Length: " << body.size() << "\r\n";
    response << "Connection: close\r\n";
    response << "Cache-Control: no-store\r\n";
    response << "Access-Control-Allow-Origin: *\r\n";
    response << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n";
    response << "Access-Control-Allow-Headers: Content-Type\r\n\r\n";
    response << body;
    return response.str();
}

string studentsJson() {
    ostringstream out;
    out << "[";
    for (size_t i = 0; i < students.size(); i++) {
        const Student& s = students[i];
        if (i) out << ",";
        out << "{\"name\":\"" << jsonEscape(s.name)
            << "\",\"id\":\"" << jsonEscape(s.id)
            << "\",\"department\":\"" << jsonEscape(s.department)
            << "\",\"marks\":" << s.marks
            << ",\"grade\":\"" << gradeFor(s.marks) << "\"}";
    }
    out << "]";
    return out.str();
}

string errorJson(const string& message) {
    return "{\"success\":false,\"message\":\"" + jsonEscape(message) + "\"}";
}

string successJson(const string& message) {
    return "{\"success\":true,\"message\":\"" + jsonEscape(message) + "\"}";
}

string readFile(const string& path) {
    ifstream file(path, ios::binary);
    if (!file) return "";
    ostringstream content;
    content << file.rdbuf();
    return content.str();
}

string mimeType(const string& path) {
    if (path.size() >= 5 && path.substr(path.size() - 5) == ".html") return "text/html";
    if (path.size() >= 4 && path.substr(path.size() - 4) == ".css") return "text/css";
    if (path.size() >= 3 && path.substr(path.size() - 3) == ".js") return "application/javascript";
    if (path.size() >= 4 && path.substr(path.size() - 4) == ".png") return "image/png";
    if (path.size() >= 4 && path.substr(path.size() - 4) == ".ico") return "image/x-icon";
    return "text/plain";
}

string urlDecode(const string& value) {
    string result;
    for (size_t i = 0; i < value.size(); i++) {
        if (value[i] == '%' && i + 2 < value.size()) {
            string hex = value.substr(i + 1, 2);
            char decoded = static_cast<char>(strtol(hex.c_str(), nullptr, 16));
            result += decoded;
            i += 2;
        } else if (value[i] == '+') result += ' ';
        else result += value[i];
    }
    return result;
}

string handleRequest(const string& method, const string& rawPath, const string& body) {
    string path = rawPath.substr(0, rawPath.find('?'));

    if (method == "OPTIONS") {
        return makeResponse(204, "No Content", "text/plain", "");
    }

    // API: get all student records.
    if (method == "GET" && path == "/api/students") {
        return makeResponse(200, "OK", "application/json", studentsJson());
    }

    // API: add a new student.
    if (method == "POST" && path == "/api/students") {
        Student s;
        s.name = trim(getJsonString(body, "name"));
        s.id = trim(getJsonString(body, "id"));
        s.department = trim(getJsonString(body, "department"));
        bool validMarks = false;
        s.marks = getJsonNumber(body, "marks", validMarks);

        if (s.name.empty() || s.id.empty() || s.department.empty())
            return makeResponse(400, "Bad Request", "application/json", errorJson("Please fill in all student fields."));
        if (!safeField(s.name) || !safeField(s.id) || !safeField(s.department))
            return makeResponse(400, "Bad Request", "application/json", errorJson("Fields cannot contain the | character or new lines."));
        if (!validMarks || s.marks < 0 || s.marks > 100)
            return makeResponse(400, "Bad Request", "application/json", errorJson("Marks must be a number from 0 to 100."));
        if (findStudent(s.id) != -1)
            return makeResponse(409, "Conflict", "application/json", errorJson("That student ID already exists."));

        students.push_back(s);
        saveStudents();
        return makeResponse(201, "Created", "application/json", successJson("Student added successfully."));
    }

    // API: update a student using their ID.
    if (method == "PUT" && path.rfind("/api/students/", 0) == 0) {
        string id = urlDecode(path.substr(string("/api/students/").size()));
        int index = findStudent(id);
        if (index == -1)
            return makeResponse(404, "Not Found", "application/json", errorJson("Student not found."));

        string name = trim(getJsonString(body, "name"));
        string department = trim(getJsonString(body, "department"));
        bool validMarks = false;
        double marks = getJsonNumber(body, "marks", validMarks);

        if (name.empty() || department.empty() || !safeField(name) || !safeField(department))
            return makeResponse(400, "Bad Request", "application/json", errorJson("Enter a valid name and department."));
        if (!validMarks || marks < 0 || marks > 100)
            return makeResponse(400, "Bad Request", "application/json", errorJson("Marks must be a number from 0 to 100."));

        students[index].name = name;
        students[index].department = department;
        students[index].marks = marks;
        saveStudents();
        return makeResponse(200, "OK", "application/json", successJson("Student updated successfully."));
    }

    // API: delete a student using their ID.
    if (method == "DELETE" && path.rfind("/api/students/", 0) == 0) {
        string id = urlDecode(path.substr(string("/api/students/").size()));
        int index = findStudent(id);
        if (index == -1)
            return makeResponse(404, "Not Found", "application/json", errorJson("Student not found."));

        students.erase(students.begin() + index);
        saveStudents();
        return makeResponse(200, "OK", "application/json", successJson("Student deleted successfully."));
    }

    // Serve the website files from this folder.
    string filePath = path;
    if (filePath == "/" || filePath.empty()) filePath = "/index.html";
    if (filePath.find("..") != string::npos)
        return makeResponse(403, "Forbidden", "text/plain", "Forbidden");

    string localFile = filePath.substr(1);
    string content = readFile(localFile);
    if (content.empty())
        return makeResponse(404, "Not Found", "text/plain", "File not found: " + localFile);

    return makeResponse(200, "OK", mimeType(localFile), content);
}

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Could not start Windows networking.\n";
        return 1;
    }
#endif

    loadStudents();

    socket_t serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET_VALUE) {
        cerr << "Could not create server socket.\n";
        return 1;
    }

    int reuse = 1;
#ifdef _WIN32
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));
#else
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
#endif

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        cerr << "Could not use port " << PORT << ". Close another server or change PORT.\n";
        closeSocket(serverSocket);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (listen(serverSocket, 10) < 0) {
        cerr << "Could not start listening.\n";
        closeSocket(serverSocket);
        return 1;
    }

    cout << "\n============================================\n";
    cout << " STUDENT MANAGEMENT SYSTEM - C++ BACKEND\n";
    cout << "============================================\n";
    cout << "Server is running at: http://localhost:" << PORT << "\n";
    cout << "Keep this window open while using the website.\n";
    cout << "Press Ctrl+C to stop the server.\n\n";

    while (true) {
        sockaddr_in clientAddress{};
#ifdef _WIN32
        int clientLength = sizeof(clientAddress);
#else
        socklen_t clientLength = sizeof(clientAddress);
#endif
        socket_t clientSocket = accept(serverSocket, reinterpret_cast<sockaddr*>(&clientAddress), &clientLength);
        if (clientSocket == INVALID_SOCKET_VALUE) continue;

        string request;
        char buffer[4096];
        size_t headerEnd = string::npos;
        size_t contentLength = 0;

        // Read until the complete HTTP headers arrive.
        while ((headerEnd = request.find("\r\n\r\n")) == string::npos) {
#ifdef _WIN32
            int received = recv(clientSocket, buffer, sizeof(buffer), 0);
#else
            ssize_t received = recv(clientSocket, buffer, sizeof(buffer), 0);
#endif
            if (received <= 0) break;
            request.append(buffer, received);
            if (request.size() > 1024 * 1024) break;
        }

        if (headerEnd != string::npos) {
            string headers = request.substr(0, headerEnd);
            istringstream headerStream(headers);
            string method, path, version;
            headerStream >> method >> path >> version;

            size_t lengthPos = headers.find("Content-Length:");
            if (lengthPos != string::npos) {
                lengthPos += string("Content-Length:").size();
                while (lengthPos < headers.size() && headers[lengthPos] == ' ') lengthPos++;
                contentLength = static_cast<size_t>(strtoul(headers.c_str() + lengthPos, nullptr, 10));
            }

            size_t bodyStart = headerEnd + 4;
            while (request.size() - bodyStart < contentLength) {
#ifdef _WIN32
                int received = recv(clientSocket, buffer, sizeof(buffer), 0);
#else
                ssize_t received = recv(clientSocket, buffer, sizeof(buffer), 0);
#endif
                if (received <= 0) break;
                request.append(buffer, received);
            }

            string body = request.substr(bodyStart, contentLength);
            string response = handleRequest(method, path, body);
            size_t sent = 0;
            while (sent < response.size()) {
#ifdef _WIN32
                int count = send(clientSocket, response.c_str() + sent,
                                 static_cast<int>(response.size() - sent), 0);
#else
                ssize_t count = send(clientSocket, response.c_str() + sent,
                                     response.size() - sent, 0);
#endif
                if (count <= 0) break;
                sent += static_cast<size_t>(count);
            }
        }

        closeSocket(clientSocket);
    }

    closeSocket(serverSocket);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
