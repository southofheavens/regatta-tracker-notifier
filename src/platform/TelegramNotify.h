#pragma once

#include <Poco/Types.h>

#include <string>

namespace RGT::Notifier
{

/// @throw Poco::Exception и производные при сетевой / HTTP ошибке
void sendTelegramText(const std::string & token, Poco::Int64 chatId, const std::string & text);

} // namespace RGT::Notifier
