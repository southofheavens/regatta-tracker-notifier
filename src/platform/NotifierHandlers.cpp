#include <NotifierConsume.h>
#include <TelegramNotify.h>

#include <format>
#include <iostream>

#include <Poco/Exception.h>
#include <Poco/Data/Data.h>

#include <Poco/JSON/Object.h>
#include <Poco/JSON/Parser.h>

#include <RGT/Devkit/General.h>

namespace RGT::Notifier
{

bool notifierTasksHandler(const std::string & message, NotifierContext & ctx)
{
    uint64_t raceId = 0;
    try
    {
        Poco::JSON::Parser parser;
        Poco::Dynamic::Var var = parser.parse(message);
        Poco::JSON::Object::Ptr obj = var.extract<Poco::JSON::Object::Ptr>();
        if (not obj->has("n")) {
            std::cerr << "notifier: JSON without \"n\"" << std::endl;
            return false;
        }
        raceId = obj->get("n").convert<uint64_t>();
    }
    catch (const std::exception & e)
    {
        std::cerr << std::format("notifier: bad JSON {}: {}\n", message, e.what());
        return false;
    }

    std::optional<std::string> token = RGT::Devkit::getEnv("TELEGRAM_BOT_TOKEN");
    if (not token.has_value() or token->empty()) {
        std::cerr << "notifier: TELEGRAM_BOT_TOKEN is not set\n";
        return false;
    }

    Poco::Data::Session session = ctx.psqlSubsystem.getPool().get();

    uint64_t raceIdUse = raceId;
    Poco::Int64 participantsTotal = 0;
    session
        << "SELECT COUNT(*) FROM participations WHERE race_id = $1 AND role = 'participant'",
        Poco::Data::Keywords::use(raceIdUse),
        Poco::Data::Keywords::into(participantsTotal),
        Poco::Data::Keywords::now;

    std::vector<Poco::Int64> chatIds;
    session
        << "SELECT DISTINCT u.tg_chat_id FROM participations p "
        "INNER JOIN users u ON u.id = p.user_id "
        "WHERE p.race_id = $1 AND p.role = 'participant' AND u.tg_chat_id IS NOT NULL",
        Poco::Data::Keywords::use(raceIdUse),
        Poco::Data::Keywords::into(chatIds),
        Poco::Data::Keywords::now;

    if (chatIds.empty()) {
        std::cerr << std::format(
            "notifier: no Telegram recipients for race {} (participants={}, with tg_chat_id=0). "
            "Link chat via /link <login> in the bot, or race was already deleted from DB.\n",
            raceId,
            participantsTotal);
        return true;
    }

    std::string const text = std::format("Отчёт по гонке {} готов.", raceId);
    for (Poco::Int64 chatId : chatIds)
    {
        try {
            sendTelegramText(*token, chatId, text);
            std::cerr << std::format("notifier: telegram sent to chat {} (race {})\n", chatId, raceId)
                      << std::flush;
        }
        catch (const Poco::Exception & e)
        {
            std::cerr << std::format("notifier: telegram chat {} failed: {}\n", chatId, e.displayText())
                      << std::flush;
        }
        catch (const std::exception & e)
        {
            std::cerr << std::format("notifier: telegram chat {} failed: {}\n", chatId, e.what())
                      << std::flush;
        }
    }

    return true;
}

} // namespace RGT::Notifier
