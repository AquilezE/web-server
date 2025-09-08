#ifndef URI_H_
#define URI_H_

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <stdint.h>


namespace dumbhttpserver {

    class Uri{

        public:
        Uri() = default;
        explicit Uri(const std::string& path): path_(path) {
            SetPathToLowerCase();
        }

        ~Uri() = default;

        inline bool operator<(const Uri& other) const {
            return path_ < other.path_;
        }
        inline bool operator==(const Uri& other) const {
            return path_ == other.path_;
        }


        void SetPath(const std::string& path){
            path_ = path;
            SetPathToLowerCase();
        }


        std::string path() const {
            return path_;
        }
        std::string scheme() const {
            return scheme_;
        }
        std::string host() const {
            return host_;
        }
        uint16_t port() const {
            return port_;
        }

        private:
        //only the path for now!!
        std::string path_;
        std::string scheme_;
        std::string host_;
        uint16_t port_;


        void SetPathToLowerCase(){
            std::transform(path_.begin(), path_.end(), path_.begin(),
                           [](char c){ return std::tolower(c); });
        }

  };
}

#endif // URI_H_