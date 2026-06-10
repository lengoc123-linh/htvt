#include <iostream>
#include <fstream>
#include <string>

#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/error-model.h"
#include "ns3/rng-seed-manager.h"
#include "ns3/tcp-newreno.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("TcpNewRenoCompare");

int
main(int argc, char *argv[])
{
  uint32_t path = 0;
  uint32_t segmentSize = 2048;
  uint32_t rngRun = 1;
  double simTime = 30.0;

  CommandLine cmd;
  cmd.AddValue("path", "0 = path 0, 1 = path 1", path);
  cmd.AddValue("segmentSize", "TCP segment size in bytes", segmentSize);
  cmd.AddValue("rngRun", "Random run number", rngRun);
  cmd.Parse(argc, argv);

  RngSeedManager::SetSeed(1);
  RngSeedManager::SetRun(rngRun);

  Config::SetDefault("ns3::TcpSocket::SegmentSize", UintegerValue(segmentSize));
  Config::SetDefault("ns3::TcpL4Protocol::SocketType",
                     TypeIdValue(TcpNewReno::GetTypeId()));

  std::string dataRate;
  std::string delay;
  double errorRate;

  if (path == 0)
    {
      dataRate = "2Mbps";
      delay = "10ms";
      errorRate = 0.002;
    }
  else
    {
      dataRate = "1Mbps";
      delay = "30ms";
      errorRate = 0.003;
    }

  NodeContainer nodes;
  nodes.Create(2);

  PointToPointHelper p2p;
  p2p.SetDeviceAttribute("DataRate", StringValue(dataRate));
  p2p.SetChannelAttribute("Delay", StringValue(delay));
  p2p.SetQueue("ns3::DropTailQueue",
               "Mode", StringValue("QUEUE_MODE_PACKETS"),
               "MaxPackets", UintegerValue(10));

  NetDeviceContainer devices = p2p.Install(nodes.Get(0), nodes.Get(1));

  Ptr<RateErrorModel> em = CreateObject<RateErrorModel>();
  em->SetAttribute("ErrorRate", DoubleValue(errorRate));
  em->SetAttribute("ErrorUnit", StringValue("ERROR_UNIT_PACKET"));

  devices.Get(1)->SetAttribute("ReceiveErrorModel", PointerValue(em));

  InternetStackHelper internet;
  internet.Install(nodes);

  Ipv4AddressHelper address;
  address.SetBase("10.1.1.0", "255.255.255.0");

  Ipv4InterfaceContainer interfaces = address.Assign(devices);

  Ipv4GlobalRoutingHelper::PopulateRoutingTables();

  uint16_t port = 9;

  PacketSinkHelper sinkHelper("ns3::TcpSocketFactory",
                              InetSocketAddress(Ipv4Address::GetAny(), port));

  ApplicationContainer sinkApp = sinkHelper.Install(nodes.Get(1));
  sinkApp.Start(Seconds(0.0));
  sinkApp.Stop(Seconds(simTime + 5.0));

  Address sinkAddress(InetSocketAddress(interfaces.GetAddress(1), port));

  BulkSendHelper source("ns3::TcpSocketFactory", sinkAddress);
  source.SetAttribute("MaxBytes", UintegerValue(0));

  ApplicationContainer sourceApp = source.Install(nodes.Get(0));
  sourceApp.Start(Seconds(0.0));
  sourceApp.Stop(Seconds(simTime));

  if (path == 0)
    {
      p2p.EnablePcapAll("tcp-newreno-path0");
    }
  else
    {
      p2p.EnablePcapAll("tcp-newreno-path1");
    }

  Simulator::Stop(Seconds(simTime + 5.0));
  Simulator::Run();

  Ptr<PacketSink> sink = DynamicCast<PacketSink>(sinkApp.Get(0));
  uint64_t rxBytes = sink->GetTotalRx();

  double throughputMbps = rxBytes * 8.0 / simTime / 1000000.0;

  std::cout << "TCP NewReno result" << std::endl;
  std::cout << "Path = " << path << std::endl;
  std::cout << "DataRate = " << dataRate << std::endl;
  std::cout << "Delay = " << delay << std::endl;
  std::cout << "ErrorRate = " << errorRate << std::endl;
  std::cout << "SegmentSize = " << segmentSize << " bytes" << std::endl;
  std::cout << "RxBytes = " << rxBytes << std::endl;
  std::cout << "Throughput = " << throughputMbps << " Mbps" << std::endl;

  std::ofstream out("tcp_newreno_result.csv", std::ios::app);

  std::ifstream check("tcp_newreno_result.csv");
  bool emptyFile = check.peek() == std::ifstream::traits_type::eof();
  check.close();

  if (emptyFile)
    {
      out << "algorithm,path,dataRate,delay,errorRate,segmentSize,rxBytes,simTime,throughputMbps\n";
    }

  out << "TCP_NewReno" << ","
      << path << ","
      << dataRate << ","
      << delay << ","
      << errorRate << ","
      << segmentSize << ","
      << rxBytes << ","
      << simTime << ","
      << throughputMbps
      << std::endl;

  out.close();

  Simulator::Destroy();

  return 0;
}