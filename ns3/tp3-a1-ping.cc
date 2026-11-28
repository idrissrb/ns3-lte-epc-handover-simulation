/*
 * TP3 - Partie A - Question 1
 * Scenario LTE/EPC minimal (inspire de lena-simple-epc.cc) :
 *   RemoteHost <--p2p (SGi)--> PGW/SGW <--S1-U (GTP-U)--> eNodeB <--radio Uu--> UE
 * Verification de la connectivite de bout en bout par ping :
 *   - ping descendant : RemoteHost -> UE
 *   - ping montant    : UE -> RemoteHost
 *
 * Execution :  ./ns3 run "tp3-a1-ping --distance=100 --simTime=5"
 */

#include "ns3/core-module.h"
#include "ns3/internet-apps-module.h"
#include "ns3/internet-module.h"
#include "ns3/lte-module.h"
#include "ns3/mobility-module.h"
#include "ns3/point-to-point-module.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("Tp3A1Ping");

// Callback appele a chaque reponse ICMP Echo Reply recue : on affiche le RTT
static void
RttTrace(std::string sens, uint16_t seq, Time rtt)
{
    std::cout << "  [" << sens << "] t=" << Simulator::Now().GetSeconds() << " s  icmp_seq=" << seq
              << "  RTT=" << rtt.GetMilliSeconds() << " ms" << std::endl;
}

int
main(int argc, char* argv[])
{
    double distance = 100.0; // distance UE - eNodeB (m)
    double simTime = 5.0;    // duree de la simulation (s)
    bool pcap = true;

    CommandLine cmd(__FILE__);
    cmd.AddValue("distance", "Distance UE - eNodeB (m)", distance);
    cmd.AddValue("simTime", "Duree de la simulation (s)", simTime);
    cmd.AddValue("pcap", "Activer les captures pcap de tous les liens p2p (SGi, S5, S11, S1-U)", pcap);
    cmd.Parse(argc, argv);

    // ---- 1. Helpers LTE (radio) et EPC (coeur de reseau)
    Ptr<LteHelper> lteHelper = CreateObject<LteHelper>();
    Ptr<PointToPointEpcHelper> epcHelper = CreateObject<PointToPointEpcHelper>();
    lteHelper->SetEpcHelper(epcHelper); // l'EPC cree automatiquement SGW, PGW et MME
    Ptr<Node> pgw = epcHelper->GetPgwNode();

    // ---- 2. RemoteHost (serveur "Internet") relie au PGW par un lien p2p (interface SGi)
    NodeContainer remoteHostContainer;
    remoteHostContainer.Create(1);
    Ptr<Node> remoteHost = remoteHostContainer.Get(0);
    InternetStackHelper internet;
    internet.Install(remoteHostContainer);

    PointToPointHelper p2ph;
    p2ph.SetDeviceAttribute("DataRate", DataRateValue(DataRate("100Gb/s")));
    p2ph.SetDeviceAttribute("Mtu", UintegerValue(1500));
    p2ph.SetChannelAttribute("Delay", TimeValue(MilliSeconds(10)));
    NetDeviceContainer internetDevices = p2ph.Install(pgw, remoteHost);

    Ipv4AddressHelper ipv4h;
    ipv4h.SetBase("1.0.0.0", "255.0.0.0");
    Ipv4InterfaceContainer internetIpIfaces = ipv4h.Assign(internetDevices);
    Ipv4Address remoteHostAddr = internetIpIfaces.GetAddress(1); // 1.0.0.2

    // Le RemoteHost doit savoir que le reseau des UE (7.0.0.0/8) se trouve derriere le PGW
    Ipv4StaticRoutingHelper ipv4RoutingHelper;
    Ptr<Ipv4StaticRouting> remoteHostStaticRouting =
        ipv4RoutingHelper.GetStaticRouting(remoteHost->GetObject<Ipv4>());
    remoteHostStaticRouting->AddNetworkRouteTo(Ipv4Address("7.0.0.0"), Ipv4Mask("255.0.0.0"), 1);

    // ---- 3. Noeuds eNodeB et UE + mobilite (positions fixes pour ce test)
    NodeContainer enbNodes;
    enbNodes.Create(1);
    NodeContainer ueNodes;
    ueNodes.Create(1);

    Ptr<ListPositionAllocator> pos = CreateObject<ListPositionAllocator>();
    pos->Add(Vector(0, 0, 0));        // eNodeB a l'origine
    pos->Add(Vector(distance, 0, 0)); // UE a "distance" metres
    MobilityHelper mobility;
    mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobility.SetPositionAllocator(pos);
    mobility.Install(enbNodes);
    mobility.Install(ueNodes);

    // ---- 4. Equipements radio LTE, pile IP de l'UE, adresse IP et attachement
    NetDeviceContainer enbLteDevs = lteHelper->InstallEnbDevice(enbNodes);
    NetDeviceContainer ueLteDevs = lteHelper->InstallUeDevice(ueNodes);

    internet.Install(ueNodes);
    Ipv4InterfaceContainer ueIpIface = epcHelper->AssignUeIpv4Address(ueLteDevs); // 7.0.0.2

    // Route par defaut de l'UE -> passerelle 7.0.0.1 (le PGW)
    Ptr<Ipv4StaticRouting> ueStaticRouting =
        ipv4RoutingHelper.GetStaticRouting(ueNodes.Get(0)->GetObject<Ipv4>());
    ueStaticRouting->SetDefaultRoute(epcHelper->GetUeDefaultGatewayAddress(), 1);

    // Attachement : procedure RRC + NAS ; active automatiquement la porteuse EPS par defaut
    lteHelper->Attach(ueLteDevs.Get(0), enbLteDevs.Get(0));

    std::cout << "RemoteHost : " << remoteHostAddr << "   UE : " << ueIpIface.GetAddress(0)
              << "   passerelle UE (PGW) : " << epcHelper->GetUeDefaultGatewayAddress()
              << "   distance UE-eNB = " << distance << " m" << std::endl;
    std::cout << "Noeuds : PGW=" << pgw->GetId() << " SGW=" << epcHelper->GetSgwNode()->GetId()
              << " RemoteHost=" << remoteHost->GetId() << " eNodeB=" << enbNodes.Get(0)->GetId()
              << " UE=" << ueNodes.Get(0)->GetId() << std::endl;

    // ---- 5. Applications Ping (ICMP Echo) dans les deux sens
    PingHelper pingDl(ueIpIface.GetAddress(0)); // RemoteHost -> UE
    pingDl.SetAttribute("Interval", TimeValue(Seconds(1.0)));
    pingDl.SetAttribute("Size", UintegerValue(56));
    pingDl.SetAttribute("VerboseMode", EnumValue(Ping::VerboseMode::QUIET));
    ApplicationContainer appDl = pingDl.Install(remoteHost);
    appDl.Start(Seconds(1.0)); // on laisse le temps a l'UE de s'attacher
    appDl.Stop(Seconds(simTime - 0.5));

    PingHelper pingUl(remoteHostAddr); // UE -> RemoteHost
    pingUl.SetAttribute("Interval", TimeValue(Seconds(1.0)));
    pingUl.SetAttribute("Size", UintegerValue(56));
    pingUl.SetAttribute("VerboseMode", EnumValue(Ping::VerboseMode::QUIET));
    ApplicationContainer appUl = pingUl.Install(ueNodes.Get(0));
    appUl.Start(Seconds(1.5));
    appUl.Stop(Seconds(simTime - 0.5));

    appDl.Get(0)->TraceConnectWithoutContext("Rtt", MakeBoundCallback(&RttTrace, "RH -> UE"));
    appUl.Get(0)->TraceConnectWithoutContext("Rtt", MakeBoundCallback(&RttTrace, "UE -> RH"));

    // ---- 6. Traces
    lteHelper->EnableTraces(); // DlRlcStats.txt, UlRlcStats.txt, DlPdcpStats.txt, ...
    if (pcap)
    {
        // Un fichier par (noeud, interface) : tp3-a1-<noeud>-<interface>.pcap
        // Les liens EPC (S1-U, S5, S11) sont aussi des PointToPointNetDevice : ils sont captures
        p2ph.EnablePcapAll("tp3-a1");
    }

    Simulator::Stop(Seconds(simTime));
    Simulator::Run();
    Simulator::Destroy();
    return 0;
}
