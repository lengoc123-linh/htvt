/* -*- Mode:C++; c-file-style:"gnu"; indent-tabs-mode:nil; -*- */

#include <string>
#include <fstream>
#include <iostream>

#include "ns3/core-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/internet-module.h"
#include "ns3/applications-module.h"
#include "ns3/network-module.h"
#include "ns3/packet-sink.h"
#include "ns3/mp-tcp-packet-sink.h"
#include "ns3/error-model.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("MpTcpBulkSendExample");

int
main(int argc, char *argv[])
{
  double appStartTime = 0.0;
  double appStopTime = 30.0;
  double simulationStopTime = 35.0;

  LogComponentEnable("MpTcpSocketBase", LOG_INFO);

  Config::SetDefault("ns3::Ipv4GlobalRouting::FlowEcmpRouting", BooleanValue(true));
  Config::SetDefault("ns3::TcpSocket::SegmentSize", UintegerValue(2048));
  Config::SetDefault("ns3::TcpSocket::DelAckCount", UintegerValue(0));

  Config::SetDefault("ns3::DropTailQueue::Mode", StringValue("QUEUE_MODE_PACKETS"));
  Config::SetDefault("ns3::DropTailQueue::MaxPackets", UintegerValue(10));

  Config::SetDefault("ns3::TcpL4Protocol::SocketType",
                     TypeIdValue(MpTcpSocketBase::GetTypeId()));

  Config::SetDefault("ns3::MpTcpSocketBase::MaxSubflows", UintegerValue(2));
  Config::SetDefault("ns3::MpTcpSocketBase::CongestionControl",
                     StringValue("Linked_Increases"));
  Config::SetDefault("ns3::MpTcpSocketBase::PathManagement",
                     StringValue("NdiffPorts"));

  NodeContainer nodes;
  nodes.Create(2);

  InternetStackHelper internet;
  internet.Install(nodes);

  // =========================
  // Path 1: nhanh hơn
  // =========================
  PointToPointHelper p2p1;
  p2p1.SetDeviceAttribute("DataRate", StringValue("2Mbps"));
  p2p1.SetChannelAttribute("Delay", StringValue("10ms"));

  NetDeviceContainer dev1 = p2p1.Install(nodes.Get(0), nodes.Get(1));

  Ipv4AddressHelper ipv4_1;
  ipv4_1.SetBase("10.1.1.0", "255.255.255.0");
  Ipv4InterfaceContainer if1 = ipv4_1.Assign(dev1);

  // =========================
  // Path 2: chậm hơn
  // =========================
  PointToPointHelper p2p2;
  p2p2.SetDeviceAttribute("DataRate", StringValue("1Mbps"));
  p2p2.SetChannelAttribute("Delay", StringValue("30ms"));

  NetDeviceContainer dev2 = p2p2.Install(nodes.Get(0), nodes.Get(1));

  Ipv4AddressHelper ipv4_2;
  ipv4_2.SetBase("10.1.2.0", "255.255.255.0");
  Ipv4InterfaceContainer if2 = ipv4_2.Assign(dev2);

  // =========================
  // Tao mat goi tren path 1
  // =========================
  Ptr<RateErrorModel> em1 = CreateObject<RateErrorModel>();
  em1->SetAttribute("ErrorRate", DoubleValue(0.002));
  em1->SetAttribute("ErrorUnit", StringValue("ERROR_UNIT_PACKET"));
  dev1.Get(1)->SetAttribute("ReceiveErrorModel", PointerValue(em1));

  // =========================
  // Tao mat goi tren path 2
  // =========================
  Ptr<RateErrorModel> em2 = CreateObject<RateErrorModel>();
  em2->SetAttribute("ErrorRate", DoubleValue(0.003));
  em2->SetAttribute("ErrorUnit", StringValue("ERROR_UNIT_PACKET"));
  dev2.Get(1)->SetAttribute("ReceiveErrorModel", PointerValue(em2));

  Ipv4GlobalRoutingHelper::PopulateRoutingTables();

  uint16_t port = 9;

  // =========================
  // Receiver: MPTCP Packet Sink
  // =========================
  MpTcpPacketSinkHelper sink("ns3::TcpSocketFactory",
                             InetSocketAddress(Ipv4Address::GetAny(), port));

  ApplicationContainer sinkApps = sink.Install(nodes.Get(1));
  sinkApps.Start(Seconds(appStartTime));
  sinkApps.Stop(Seconds(appStopTime));

  // =========================
  // Sender: MPTCP Bulk Send
  // =========================
  MpTcpBulkSendHelper source("ns3::TcpSocketFactory",
                             InetSocketAddress(Ipv4Address(if1.GetAddress(1)), port));

  source.SetAttribute("MaxBytes", UintegerValue(0));

  ApplicationContainer sourceApps = source.Install(nodes.Get(0));
  sourceApps.Start(Seconds(appStartTime));
  sourceApps.Stop(Seconds(appStopTime));

  // =========================
  // PCAP
  // =========================
  p2p1.EnablePcapAll("lia-path1");
  p2p2.EnablePcapAll("lia-path2");

  NS_LOG_INFO("Run Simulation.");

  Simulator::Stop(Seconds(simulationStopTime));
  Simulator::Run();

  // =========================
  // Tinh throughput MPTCP
  // =========================
  Ptr<MpTcpPacketSink> mpTcpSink = DynamicCast<MpTcpPacketSink>(sinkApps.Get(0));

  uint64_t rxBytes = 0;

  if (mpTcpSink)
    {
      rxBytes = mpTcpSink->GetTotalRx();
    }
  else
    {
      std::cout << "ERROR: Khong cast duoc sinkApps.Get(0) sang MpTcpPacketSink" << std::endl;
    }

  double transmissionTime = appStopTime - appStartTime;
  double throughputMbps = rxBytes * 8.0 / transmissionTime / 1000000.0;

  std::cout << "================ MPTCP Throughput ================" << std::endl;
  std::cout << "Algorithm = LIA_MPTCP" << std::endl;
  std::cout << "RxBytes = " << rxBytes << " bytes" << std::endl;
  std::cout << "Transmission time = " << transmissionTime << " s" << std::endl;
  std::cout << "MPTCP Throughput = " << throughputMbps << " Mbps" << std::endl;
  std::cout << "===================================================" << std::endl;

  std::ofstream throughputFile("lia_mptcp_throughput.csv", std::ios::out);
  throughputFile << "algorithm,rxBytes,transmissionTime,throughputMbps\n";
  throughputFile << "LIA_MPTCP" << ","
                 << rxBytes << ","
                 << transmissionTime << ","
                 << throughputMbps
                 << std::endl;
  throughputFile.close();

  Simulator::Destroy();

  NS_LOG_INFO("Done.");

  return 0;
}