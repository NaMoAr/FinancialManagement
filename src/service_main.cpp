#include "../header/FileAccountRepository.hpp"
#include "../header/LedgerService.hpp"
#ifdef USE_POSTGRES
#include "../header/PostgresAccountRepository.hpp"
#endif

#include <arpa/inet.h>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <memory>
#include <netinet/in.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace {

std::string Trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\"')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\"')) {
        --end;
    }
    return s.substr(start, end - start);
}

std::map<std::string, std::string> ParseJsonObject(const std::string& body) {
    std::map<std::string, std::string> out;
    if (body.size() < 2) {
        return out;
    }

    std::string inner = body;
    if (!inner.empty() && inner[0] == '{') {
        inner = inner.substr(1);
    }
    if (!inner.empty() && inner[inner.size() - 1] == '}') {
        inner = inner.substr(0, inner.size() - 1);
    }

    std::stringstream ss(inner);
    std::string pair;
    while (std::getline(ss, pair, ',')) {
        size_t colon = pair.find(':');
        if (colon == std::string::npos) {
            continue;
        }
        std::string key = Trim(pair.substr(0, colon));
        std::string value = Trim(pair.substr(colon + 1));
        out[key] = value;
    }

    return out;
}

std::string JsonAccount(const AccountRecord& a) {
    std::stringstream out;
    out << "{\"id\":" << a.id
        << ",\"type\":\"" << a.type << "\""
        << ",\"balance\":" << a.balance
        << ",\"monthly_home_rent\":" << a.monthlyHomeRent
        << ",\"stock_num\":" << a.stockNum
        << ",\"stock_price\":" << a.stockPrice
        << "}";
    return out.str();
}

std::string BuildResponse(int statusCode, const std::string& body) {
    std::string statusText = "OK";
    if (statusCode == 400) statusText = "Bad Request";
    if (statusCode == 401) statusText = "Unauthorized";
    if (statusCode == 404) statusText = "Not Found";
    if (statusCode == 500) statusText = "Internal Server Error";

    std::stringstream response;
    response << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";
    response << "Content-Type: application/json\r\n";
    response << "Content-Length: " << body.size() << "\r\n";
    response << "Connection: close\r\n\r\n";
    response << body;
    return response.str();
}

bool ReadHttpRequest(int socketFd, std::string& method, std::string& path, std::string& body) {
    std::string buffer;
    char chunk[1024];

    while (buffer.find("\r\n\r\n") == std::string::npos) {
        ssize_t readBytes = read(socketFd, chunk, sizeof(chunk));
        if (readBytes <= 0) {
            return false;
        }
        buffer.append(chunk, static_cast<size_t>(readBytes));
        if (buffer.size() > 64 * 1024) {
            return false;
        }
    }

    size_t headerEnd = buffer.find("\r\n\r\n");
    std::string headers = buffer.substr(0, headerEnd);
    body = buffer.substr(headerEnd + 4);

    std::stringstream hs(headers);
    std::string requestLine;
    if (!std::getline(hs, requestLine)) {
        return false;
    }
    if (!requestLine.empty() && requestLine[requestLine.size() - 1] == '\r') {
        requestLine = requestLine.substr(0, requestLine.size() - 1);
    }

    std::stringstream rl(requestLine);
    std::string httpVersion;
    rl >> method >> path >> httpVersion;
    if (method.empty() || path.empty()) {
        return false;
    }

    size_t contentLength = 0;
    std::string line;
    while (std::getline(hs, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line = line.substr(0, line.size() - 1);
        }

        const std::string headerPrefix = "Content-Length:";
        if (line.compare(0, headerPrefix.size(), headerPrefix) == 0) {
            std::string value = Trim(line.substr(headerPrefix.size()));
            contentLength = static_cast<size_t>(std::atoi(value.c_str()));
        }
    }

    while (body.size() < contentLength) {
        ssize_t readBytes = read(socketFd, chunk, sizeof(chunk));
        if (readBytes <= 0) {
            return false;
        }
        body.append(chunk, static_cast<size_t>(readBytes));
    }

    if (body.size() > contentLength) {
        body = body.substr(0, contentLength);
    }

    return true;
}

std::string HandleRequest(LedgerService& service, const std::string& method, const std::string& path, const std::string& body) {
    if (method == "GET" && path == "/healthz") {
        return BuildResponse(200, "{\"status\":\"ok\"}");
    }

    if (method == "POST" && path == "/accounts") {
        std::map<std::string, std::string> json = ParseJsonObject(body);
        std::string type = json["type"];
        std::string password = json["password"];
        double initialBalance = std::atof(json["initial_balance"].c_str());
        double monthlyHomeRent = std::atof(json["monthly_home_rent"].c_str());

        ServiceResult result = service.CreateAccount(type, password, initialBalance, monthlyHomeRent);
        if (!result.ok) {
            return BuildResponse(400, std::string("{\"error\":\"") + result.message + "\"}");
        }
        return BuildResponse(201, std::string("{\"message\":\"") + result.message + "\",\"account\":" + JsonAccount(result.account) + "}");
    }

    if (method == "POST" && path == "/auth") {
        std::map<std::string, std::string> json = ParseJsonObject(body);
        int id = std::atoi(json["id"].c_str());
        std::string password = json["password"];

        ServiceResult result = service.Authenticate(id, password);
        if (!result.ok) {
            return BuildResponse(401, std::string("{\"error\":\"") + result.message + "\"}");
        }
        return BuildResponse(200, std::string("{\"message\":\"") + result.message + "\",\"account\":" + JsonAccount(result.account) + "}");
    }

    if (method == "GET" && path.find("/accounts/") == 0) {
        int id = std::atoi(path.substr(std::string("/accounts/").size()).c_str());
        ServiceResult result = service.GetAccount(id);
        if (!result.ok) {
            return BuildResponse(404, std::string("{\"error\":\"") + result.message + "\"}");
        }
        return BuildResponse(200, std::string("{\"account\":") + JsonAccount(result.account) + "}");
    }

    if (method == "POST" && path == "/transactions/deposit") {
        std::map<std::string, std::string> json = ParseJsonObject(body);
        int id = std::atoi(json["id"].c_str());
        double amount = std::atof(json["amount"].c_str());

        ServiceResult result = service.Deposit(id, amount);
        if (!result.ok) {
            return BuildResponse(400, std::string("{\"error\":\"") + result.message + "\"}");
        }
        return BuildResponse(200, std::string("{\"message\":\"") + result.message + "\",\"account\":" + JsonAccount(result.account) + "}");
    }

    if (method == "POST" && path == "/transactions/withdraw") {
        std::map<std::string, std::string> json = ParseJsonObject(body);
        int id = std::atoi(json["id"].c_str());
        double amount = std::atof(json["amount"].c_str());
        bool force = (json["force"] == "true" || json["force"] == "1");

        ServiceResult result = service.Withdraw(id, amount, force);
        if (!result.ok) {
            return BuildResponse(400, std::string("{\"error\":\"") + result.message + "\"}");
        }
        return BuildResponse(200, std::string("{\"message\":\"") + result.message + "\",\"account\":" + JsonAccount(result.account) + "}");
    }

    return BuildResponse(404, "{\"error\":\"route not found\"}");
}

} // namespace

int main() {
    const char* portEnv = std::getenv("PORT");
    int port = portEnv ? std::atoi(portEnv) : 8080;

    std::unique_ptr<AccountRepository> repository;
    const char* storageBackendEnv = std::getenv("STORAGE_BACKEND");
    std::string storageBackend = storageBackendEnv ? storageBackendEnv : "file";

#ifdef USE_POSTGRES
    if (storageBackend == "postgres") {
        const char* host = std::getenv("PGHOST");
        const char* portString = std::getenv("PGPORT");
        const char* user = std::getenv("PGUSER");
        const char* password = std::getenv("PGPASSWORD");
        const char* database = std::getenv("PGDATABASE");

        std::stringstream conn;
        conn << "host=" << (host ? host : "postgres")
             << " port=" << (portString ? portString : "5432")
             << " user=" << (user ? user : "ledger")
             << " password=" << (password ? password : "ledger")
             << " dbname=" << (database ? database : "ledger");
        repository.reset(new PostgresAccountRepository(conn.str()));
        std::cout << "storage backend: postgres" << std::endl;
    } else {
        repository.reset(new FileAccountRepository("files/ledger_accounts.csv"));
        std::cout << "storage backend: file" << std::endl;
    }
#else
    if (storageBackend == "postgres") {
        std::cerr << "postgres backend requested but service was built without PostgreSQL support; falling back to file storage." << std::endl;
    }
    repository.reset(new FileAccountRepository("files/ledger_accounts.csv"));
    std::cout << "storage backend: file" << std::endl;
#endif

    LedgerService service(repository.get(), "histories/ledger_transactions.log");

    int serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        std::cerr << "failed to create socket" << std::endl;
        return 1;
    }

    int reuse = 1;
    setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in address;
    std::memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(static_cast<uint16_t>(port));

    if (bind(serverFd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::cerr << "failed to bind on port " << port << std::endl;
        close(serverFd);
        return 1;
    }

    if (listen(serverFd, 16) < 0) {
        std::cerr << "failed to listen" << std::endl;
        close(serverFd);
        return 1;
    }

    std::cout << "ledger_service listening on port " << port << std::endl;

    while (true) {
        sockaddr_in clientAddress;
        socklen_t clientLen = sizeof(clientAddress);
        int clientFd = accept(serverFd, reinterpret_cast<sockaddr*>(&clientAddress), &clientLen);
        if (clientFd < 0) {
            continue;
        }

        std::string method;
        std::string path;
        std::string body;

        std::string response;
        if (ReadHttpRequest(clientFd, method, path, body)) {
            response = HandleRequest(service, method, path, body);
        } else {
            response = BuildResponse(400, "{\"error\":\"malformed request\"}");
        }

        (void)write(clientFd, response.c_str(), response.size());
        close(clientFd);
    }

    close(serverFd);
    return 0;
}
