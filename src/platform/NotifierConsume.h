#pragma once

#include <RGT/Devkit/Subsystems/PsqlSubsystem.h>
#include <RGT/Devkit/Subsystems/RabbitMQSubsystem.h>

#include <SimpleAmqpClient/Channel.h>

#include <functional>

namespace RGT::Notifier
{

struct NotifierContext
{
    RGT::Devkit::Subsystems::PsqlSubsystem & psqlSubsystem;
};

bool notifierTasksHandler(const std::string & message, NotifierContext & ctx);

template<typename Context>
inline void consume
(
    AmqpClient::Channel & channel,
    const std::string & queueName,
    Context & messageHandlerContext,
    std::function<bool(const std::string &, Context &)> messageHandler
)
{
    std::string consumerTag = channel.BasicConsume(queueName, "", false, false, false, 1);

    while (true)
    {
        AmqpClient::Envelope::ptr_t envelope;

        if (not channel.BasicConsumeMessage(consumerTag, envelope)) {
            throw std::runtime_error("BasicConsumeMessage failed");
        }

        std::string receivedMessage = envelope->Message()->Body();

        try
        {
            if (messageHandler(receivedMessage, messageHandlerContext)) {
                channel.BasicAck(envelope);
            }
            else {
                channel.BasicReject(envelope, false);
            }
        }
        catch (const std::exception &) {
            channel.BasicReject(envelope, false);
        }
    }
}

} // namespace RGT::Notifier
