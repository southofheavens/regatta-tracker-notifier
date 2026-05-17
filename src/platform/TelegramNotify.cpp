#include <TelegramNotify.h>

#include <iostream>
#include <sstream>
#include <thread>

#include <Poco/Exception.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/Parser.h>
#include <Poco/Net/HTTPSClientSession.h>
#include <Poco/Net/HTTPRequest.h>
#include <Poco/Net/HTTPResponse.h>
#include <Poco/StreamCopier.h>
#include <Poco/Timespan.h>

namespace
{

void sendTelegramTextOnce(const std::string & token, Poco::Int64 chatId, const std::string & text)
{
    Poco::Net::HTTPSClientSession session{"api.telegram.org", 443};
    session.setTimeout(Poco::Timespan(90, 0));

    std::string const path = std::format("/bot{}/sendMessage", token);
    Poco::Net::HTTPRequest request{Poco::Net::HTTPRequest::HTTP_POST, path};
    request.setVersion(Poco::Net::HTTPMessage::HTTP_1_1);
    request.setKeepAlive(false);
    request.setHost("api.telegram.org");
    request.setContentType("application/json");

    Poco::JSON::Object payload;
    payload.set("chat_id", chatId);
    payload.set("text", text);
    std::ostringstream bodyStream;
    payload.stringify(bodyStream);

    std::string const bodyStr = bodyStream.str();
    request.setContentLength(static_cast<std::streamsize>(bodyStr.size()));

    std::ostream & sendStream = session.sendRequest(request);
    sendStream << bodyStr;
    sendStream.flush();

    Poco::Net::HTTPResponse response;
    std::istream & responseStream = session.receiveResponse(response);
    std::string responseBody;
    Poco::StreamCopier::copyToString(responseStream, responseBody);

    if (response.getStatus() != Poco::Net::HTTPResponse::HTTP_OK)
    {
        throw Poco::Exception(std::format("telegram sendMessage HTTP {}: {}",
            static_cast<int>(response.getStatus()),
            responseBody));
    }

    Poco::JSON::Parser parser;
    Poco::JSON::Object::Ptr root = parser.parse(responseBody).extract<Poco::JSON::Object::Ptr>();
    if (not root->get("ok").convert<bool>()) {
        throw Poco::Exception(std::format("telegram sendMessage API error: {}", responseBody));
    }
}

bool isRetriableTelegramError(const Poco::Exception & e)
{
    const std::string msg = e.displayText();
    return msg.find("Timeout") != std::string::npos
        or msg.find("timeout") != std::string::npos
        or msg.find("SSL connection") != std::string::npos
        or msg.find("Connection reset") != std::string::npos
        or msg.find("Connection refused") != std::string::npos;
}

} // namespace

namespace RGT::Notifier
{

void sendTelegramText(const std::string & token, Poco::Int64 chatId, const std::string & text)
{
    constexpr int maxAttempts = 4;
    Poco::Exception lastError{"telegram sendMessage failed"};

    for (int attempt = 1; attempt <= maxAttempts; ++attempt)
    {
        try
        {
            sendTelegramTextOnce(token, chatId, text);
            if (attempt > 1) {
                std::cerr << std::format("notifier: telegram chat {} sent on attempt {}\n", chatId, attempt)
                          << std::flush;
            }
            return;
        }
        catch (const Poco::Exception & e)
        {
            lastError = e;
            if (attempt < maxAttempts and isRetriableTelegramError(e))
            {
                std::cerr << std::format(
                    "notifier: telegram chat {} attempt {}/{} failed ({}), retry...\n",
                    chatId,
                    attempt,
                    maxAttempts,
                    e.displayText())
                          << std::flush;
                std::this_thread::sleep_for(std::chrono::seconds(attempt * 2));
                continue;
            }
            throw;
        }
    }

    throw lastError;
}

} // namespace RGT::Notifier
