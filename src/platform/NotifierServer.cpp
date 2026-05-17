#include <NotifierConsume.h>
#include <NotifierServer.h>

#include <Poco/Net/NetSSL.h>

#include <RGT/Devkit/General.h>
#include <RGT/Devkit/Subsystems/PsqlSubsystem.h>
#include <RGT/Devkit/Subsystems/RabbitMQSubsystem.h>
#include <RGT/Devkit/ProjectName.h>

#include <Poco/Util/JSONConfiguration.h>

namespace RGT::Notifier
{

void NotifierServer::initialize(Poco::Util::Application & self)
{
    try
    {
        Poco::Util::JSONConfiguration::Ptr cfg = new Poco::Util::JSONConfiguration(RGT::Devkit::getConfigPath());
        self.config().add(cfg, PRIO_APPLICATION);
    }
    catch (const Poco::Exception & e)
    {
        throw std::runtime_error(std::format("Error loading JSON config: {}", e.displayText()));
    }

    RGT::Devkit::readDotEnv();
    Poco::Net::initializeSSL();

    Poco::Util::Application::addSubsystem(new RGT::Devkit::Subsystems::PsqlSubsystem());
    Poco::Util::Application::addSubsystem(new RGT::Devkit::Subsystems::RabbitMQSubsystem());

    ServerApplication::initialize(self);
}

void NotifierServer::uninitialize()
{
    Poco::Net::uninitializeSSL();
    ServerApplication::uninitialize();
}

int NotifierServer::main(const std::vector<std::string> &)
{
    NotifierContext ctx = {
        .psqlSubsystem = Poco::Util::Application::getSubsystem<RGT::Devkit::Subsystems::PsqlSubsystem>()
    };

    auto & mq = Poco::Util::Application::getSubsystem<RGT::Devkit::Subsystems::RabbitMQSubsystem>();
    consume<NotifierContext>(
        mq.getChannel(),
        "notifier_tasks",
        ctx,
        notifierTasksHandler);

    waitForTerminationRequest();
    return Application::EXIT_OK;
}

} // namespace RGT::Notifier
