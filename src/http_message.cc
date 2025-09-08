#include "http_message.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <iterator>
#include <map>
#include <type_traits>

namespace dumbhttpserver
{

    std::string to_string(HttpMethod method)
    {
        switch (method)
        {
        case HttpMethod::GET:
            return "GET";
        case HttpMethod::HEAD:
            return "HEAD";
        case HttpMethod::POST:
            return "POST";
        case HttpMethod::PUT:
            return "PUT";
        case HttpMethod::DELETE:
            return "DELETE";
        case HttpMethod::CONNECT:
            return "CONNECT";
        case HttpMethod::OPTIONS:
            return "OPTIONS";
        case HttpMethod::TRACE:
            return "TRACE";
        case HttpMethod::PATCH:
            return "PATCH";
        default:
            throw std::invalid_argument("Invalid HTTP method");
        }
    }

    std::string to_string(HttpVersion version)
    {
        switch (version)
        {
        case HttpVersion::HTTP_1_0:
            return "HTTP/1.0";
        case HttpVersion::HTTP_1_1:
            return "HTTP/1.1";
        case HttpVersion::HTTP_2_0:
            return "HTTP/2.0";
        default:
            throw std::invalid_argument("Invalid HTTP version");
        }
    }

    std::string to_string(HttpStatusCode status_code)
    {
        switch (status_code)
        {
        case HttpStatusCode::Continue:
            return "Continue";
        case HttpStatusCode::OK:
            return "OK";
        case HttpStatusCode::Accepted:
            return "Accepted";
        case HttpStatusCode::MovedPermanently:
            return "Moved Permanently";
        case HttpStatusCode::Found:
            return "Found";
        case HttpStatusCode::BadRequest:
            return "Bad Request";
        case HttpStatusCode::Forbidden:
            return "Forbidden";
        case HttpStatusCode::NotFound:
            return "Not Found";
        case HttpStatusCode::MethodNotAllowed:
            return "Method Not Allowed";
        case HttpStatusCode::ImATeapot:
            return "I'm a Teapot";
        case HttpStatusCode::InternalServerError:
            return "Internal Server Error";
        case HttpStatusCode::NotImplemented:
            return "Not Implemented";
        case HttpStatusCode::BadGateway:
            return "Bad Gateway";
        default:
            return std::string();
        }
    }

    HttpMethod string_to_http_method(const std::string &method_string)
    {

        std::string method_string_upper;
        std::transform(method_string.begin(), method_string.end(),
                       std::back_inserter(method_string_upper),
                       [](unsigned char c)
                       { return std::toupper(c); });

        if (method_string_upper == "GET")
            return HttpMethod::GET;
        else if (method_string_upper == "HEAD")
            return HttpMethod::HEAD;
        else if (method_string_upper == "POST")
            return HttpMethod::POST;
        else if (method_string_upper == "PUT")
            return HttpMethod::PUT;
        else if (method_string_upper == "DELETE")
            return HttpMethod::DELETE;
        else if (method_string_upper == "CONNECT")
            return HttpMethod::CONNECT;
        else if (method_string_upper == "OPTIONS")
            return HttpMethod::OPTIONS;
        else if (method_string_upper == "TRACE")
            return HttpMethod::TRACE;
        else if (method_string_upper == "PATCH")
            return HttpMethod::PATCH;
        else
            throw std::invalid_argument("Invalid HTTP method string: " + method_string);
    }

    HttpVersion string_to_http_version(const std::string &version_string)
    {

        std::string version_string_upper;
        std::transform(version_string.begin(), version_string.end(),
                       std::back_inserter(version_string_upper),
                       [](unsigned char c)
                       { return std::toupper(c); });

        if (version_string == "HTTP/1.0")
            return HttpVersion::HTTP_1_0;
        else if (version_string == "HTTP/1.1")
            return HttpVersion::HTTP_1_1;
        else if (version_string == "HTTP/2.0" || version_string == "HTTP/2")
            return HttpVersion::HTTP_2_0;
        else
            throw std::invalid_argument("Invalid HTTP version string: " + version_string);
    }

    std::string to_string(const HttpRequest &request)
    {
        std::ostringstream oss;

        oss << to_string(request.method()) << ' ';
        oss << request.uri().path() << ' ';
        oss << to_string(request.version()) << "\r\n";
        for (const auto &p : request.headers())
        {
            oss << p.first << ": " << p.second << "\r\n";
        }
        oss << "\r\n";
        oss << request.contents();

        return oss.str();
    }

    std::string to_string(const HttpResponse &response, bool send_content)
    {
        std::ostringstream oss;

        oss << to_string(response.version()) << ' ';
        oss << static_cast<int>(response.status_code()) << ' ';
        oss << to_string(response.status_code()) << "\r\n";
        for (const auto &p : response.headers())
            oss << p.first << ": " << p.second << "\r\n";
        oss << "\r\n";
        if (send_content)
            oss << response.contents();

        return oss.str();
    }


    HttpRequest string_to_http_request(const std::string &request_string)
    {

        std::string start_line, header_lines, message_body;
        std::istringstream iss;
        HttpRequest request;
        std::string line, method, path, version; // used for the first line
        std::string key, value;                  // used for the headers
        Uri uri;
        size_t lpos = 0, rpos = 0;

        rpos = request_string.find("\r\n", lpos);
        if (rpos == std::string::npos)
        {
            throw std::invalid_argument("Invalid HTTP response string: no CRLF found");
        }

        start_line = request_string.substr(lpos, rpos - lpos);
        lpos = rpos + 2;
        rpos = request_string.find("\r\n\r\n", lpos);

        if (rpos != std::string::npos)
        { // has a header
            header_lines = request_string.substr(lpos, rpos - lpos);
            lpos = rpos + 4;
            rpos = request_string.length();
            if (lpos < rpos)
            {
                message_body = request_string.substr(lpos, rpos - lpos);
            }
        }

        iss.clear();
        iss.str(start_line);
        iss >> method >> path >> version;
        if (!iss.good() && !iss.eof())
        {
            throw std::invalid_argument("Invalid HTTP request string: malformed start line");
        }

        request.SetMethod(string_to_http_method(method));
        request.SetUri(Uri(path));
        if (string_to_http_version(version) != request.version())
        {
            throw std::invalid_argument("Invalid HTTP request string: version mismatch");
        }

        iss.clear();
        iss.str(header_lines);

        while (std::getline(iss, line))
        {
            std::istringstream header_stream(line);
            std::getline(header_stream, key, ':');
            std::getline(header_stream, value);

            // remove whitespaces form tow strings
            key.erase(std::remove_if(key.begin(), key.end(), [](unsigned char c)
                                     { return std::isspace(c); }),
                      key.end());
            value.erase(std::remove_if(value.begin(), value.end(), [](unsigned char c)
                                       { return std::isspace(c); }),
                        value.end());

            request.SetHeader(key, value);
        }

        request.SetContent(message_body);

        return request;
    }

    HttpResponse string_to_http_response(const std::string &response_string)
    {

        throw std::logic_error("Not implemented yet");
    }

}
