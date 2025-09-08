#ifndef HTTP_SERVER_H_
#define HTTP_SERVER_H_

#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <chrono>
#include <functional>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <utility>

#include "http_message.h"
#include "uri.h"

namespace dumbhttpserver
{

    constexpr size_t KMAX_BUFFER_SIZE = 4096;

    struct EventData
    {
        EventData() : fd(0), lenght(0), cursor(0), buffer() {}
        int fd;
        size_t lenght;
        size_t cursor;
        char buffer[KMAX_BUFFER_SIZE];
    };

    // this should expect a request as argunment and return a response
    using HttpRequestHandler_t = std::function<HttpResponse(const HttpRequest &)>;

    /*
        This server consists of:
        1 main trhead
        1 listener thread (accepts new connections)
        MAYBE a thread pool for handling requests via sockets
        the number of threads in the pool is configurable
    */
    class HttpServer
    {
    public:
        explicit HttpServer(const std::string &host, std::uint16_t port);
        ~HttpServer() = default;
        HttpServer() = default;

        HttpServer(HttpServer &&) = default;
        HttpServer &operator=(HttpServer &&) = default;

        void Start();
        void Stop();

        void RegisterHttpRequestHandler(const std::string &path, HttpMethod method,
                                        const HttpRequestHandler_t callback)
        {
            Uri uri(path);
            request_handlers_[uri].insert(std::make_pair(method, std::move(callback)));
        }
        void RegisterHttpRequestHandler(const Uri &uri, HttpMethod method, const HttpRequestHandler_t callback)
        {
            request_handlers_[uri].insert(std::make_pair(method, std::move(callback)));
        }

    private:
        static constexpr int KBACKLOG_SIZE = 1000;
        static constexpr int KMAX_CONNECTIONS = 10000;
        static constexpr int KMAX_EVENTS = 10000;
        static constexpr int KTHREAD_POOL_SIZE = 5;

        std::string host_;
        std::uint16_t port_;
        int sock_fd_;
        bool is_running_;
        std::thread listener_thread_;
        std::thread worker_threads_[KTHREAD_POOL_SIZE];
        int worker_epoll_fd_[KTHREAD_POOL_SIZE];
        epoll_event worker_events_[KTHREAD_POOL_SIZE][KMAX_EVENTS];
        std::map<Uri, std::map<HttpMethod, HttpRequestHandler_t>> request_handlers_;
        std::mt19937 rng_; // random number generator
        std::uniform_int_distribution<int> sleepy_times_;

        void CreateSocket();
        void SetupEpoll();
        void Listen();
        void ProcessEvents(int worker_id);
        void HandleEpollEvent(int epoll_fd, EventData *event, std::uint32_t events);
        void HandleHttpData(const EventData &request, EventData *response);
        HttpResponse HandleHttpRequest(const HttpRequest &request);
        // void SendHttpResponse(int fd, const HttpResponse& response);

        void control_epoll_event(int epolld_fd, int op, int fd, std::uint32_t events = 0, void *data = nullptr);
    };
}

#endif // HTTP_SERVER_H_