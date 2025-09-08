#ifndef HTTP_MESSAGE_H
#define HTTP_MESSAGE_H

#include <map>
#include <string>
#include <utility>

#include "uri.h"

namespace dumbhttpserver
{

    enum class HttpMethod
    {
        GET,
        HEAD,
        POST,
        PUT,
        DELETE,
        CONNECT,
        OPTIONS,
        TRACE,
        PATCH
    };

    // only 1.1 works sadly unu
    enum HttpVersion
    {
        HTTP_1_0,
        HTTP_1_1,
        HTTP_2_0
    };

    enum class HttpStatusCode
    {
        Continue = 100,
        SwitchingProtocols = 101,
        EarlyHints = 103,
        OK = 200,
        Created = 201,
        Accepted = 202,
        NonAuthoritativeInformation = 203,
        NoContent = 204,
        ResetContent = 205,
        PartialContent = 206,
        MulripleChoices = 300,
        MovedPermanently = 301,
        Found = 302,
        NotModified = 304,
        BadRequest = 400,
        Unauthorized = 401,
        Forbidden = 403,
        NotFound = 404,
        MethodNotAllowed = 405,
        RequestTimeout = 408,
        ImATeapot = 418,
        InternalServerError = 500,
        NotImplemented = 501,
        BadGateway = 502,
        ServiceUnavailable = 503,
        GatewayTimeout = 504,
        HTTPVersionNotSupported = 505
    };

    // functions to convert between string or int to enum

    std::string to_string(HttpMethod method);
    std::string to_string(HttpVersion version);
    std::string to_string(HttpStatusCode code);
    HttpMethod string_to_http_method(const std::string &method_string);
    HttpVersion string_to_http_version(const std::string &version_string);

    class HttpMessageInterface
    {
    public:
        HttpMessageInterface() : version_(HttpVersion::HTTP_1_1) {}
        virtual ~HttpMessageInterface() = default;

        void SetHeader(const std::string &key, const std::string &value)
        {
            headers_[key] = std::move(value);
        }

        void RemoveHeaders(const std::string &key)
        {
            headers_.erase(key);
        }

        void SetContent(const std::string &content)
        {
            content_ = std::move(content);
            SetHeader("Content-Length", std::to_string(content_.size()));
        }

        void ClearContent()
        {
            content_.clear();
            RemoveHeaders("Content-Length");
        }

        HttpVersion version() const
        {
            return version_;
        }

        std::string header(const std::string &key) const
        {
            auto it = headers_.find(key);
            if (it != headers_.end())
            {
                return it->second;
            }
            return std::string();
        }

        std::map<std::string, std::string> headers() const
        {
            return headers_;
        }

        std::string contents() const
        {
            return content_;
        }
        size_t content_length() const
        {
            return content_.length();
        }

    protected:
        HttpVersion version_;
        std::map<std::string, std::string> headers_;
        std::string content_;
    };

    class HttpRequest : public HttpMessageInterface
    {
    public:
        HttpRequest() : method_(HttpMethod::GET) {}
        ~HttpRequest() = default;

        void SetMethod(HttpMethod method)
        {
            method_ = method;
        }
        void SetUri(const Uri &uri)
        {
            uri_ = uri;
        }

        HttpMethod method() const
        {
            return method_;
        }
        Uri uri() const
        {
            return uri_;
        }

        friend std::string to_string(const HttpRequest &request);
        friend HttpRequest string_to_http_request(const std::string &request_string);

    private:
        HttpMethod method_;
        Uri uri_;
    };

    class HttpResponse : public HttpMessageInterface{
        public:
        HttpResponse(): status_code_(HttpStatusCode::OK) {}
        HttpResponse(HttpStatusCode code): status_code_(code) {}
        ~HttpResponse() = default;
    
        void SetStatusCode(HttpStatusCode code){
            status_code_ = code;
        }
        HttpStatusCode status_code() const {
            return status_code_;
        }

        friend std::string to_string(const HttpResponse& response, bool send_content);
        friend HttpResponse string_to_http_response(const std::string& response_string);

        private:
        HttpStatusCode status_code_;
    
    };


// Utility functions to convert HTTP message objects to string and vice versa
std::string to_string(const HttpRequest& request);
std::string to_string(const HttpResponse& response, bool send_content = true);
HttpRequest string_to_http_request(const std::string& request_string);
HttpResponse string_to_http_response(const std::string& response_string);

}

#endif // HTTP_MESSAGE_H