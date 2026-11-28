/*
 * TP3 - Partie A - Question 6 : handover X2 entre deux eNodeB
 *
 *   eNB1 (0,0)                                   eNB2 (D,0)
 *      |-------- UE --> (vitesse constante) ---------|
 *
 * - interface X2 entre les eNodeB (AddX2Interface)
 * - handover automatique : algorithme A2-A4 base sur la RSRQ
 * - traces : RRC (HandoverStart / HandoverEndOk), mesures PHY de l'UE (RSRP/RSRQ des
 *   deux cellules), debit DL recu par fenetre de 50 ms
 *
 * Execution : ./ns3 run "tp3-a6-handover --speed=20"
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/lte-module.h"
#include "ns3/mobility-module.h"
#include "ns3/point-to-point-module.h"

#include <fstream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("Tp3A6Handover");

static std::ofstream g_meas;    // mesures RSRP/RSRQ de l'UE
static std::ofstream g_events;  // evenements RRC
static std::ofstream g_thr;     // debit DL par fenetre
static uint64_t g_rxBytes = 0;  // octets DL recus dans la fenetre courante
static const double BIN = 0.05; // largeur de la fenetre de debit (s)
static uint64_t g_txPkts = 0;   // paquets DL emis par le RemoteHost
static uint64_t g_rxPkts = 0;   // paquets DL recus par l'UE

// ---- Callbacks RRC (cote UE)
void
HandoverStart(std::string ctx, uint64_t imsi, uint16_t cellId, uint16_t rnti, uint16_t target)
{
    double t = Simulator::Now().GetSeconds();
    std::cout << "t=" << t << " s : HANDOVER START  UE " << imsi << "  cellule " << cellId
              << " -> " << target << std::endl;
    g_events << t << "\tSTART\t" << cellId << "\t" << target << "\n";
}

void
HandoverEndOk(std::string ctx, uint64_t imsi, uint16_t cellId, uint16_t rnti)
{
    double t = Simulator::Now().GetSeconds();
    std::cout << "t=" << t << " s : HANDOVER OK     UE " << imsi << "  maintenant sur cellule "
              << cellId << " (RNTI " << rnti << ")" << std::endl;
    g_events << t << "\tEND_OK\t" << cellId << "\t" << rnti << "\n";
}

void
ConnectionEstablished(std::string ctx, uint64_t imsi, uint16_t cellId, uint16_t rnti)
{
    double t = Simulator::Now().GetSeconds();
    std::cout << "t=" << t << " s : UE " << imsi << " connecte a la cellule " << cellId
              << std::endl;
    g_events << t << "\tCONNECTED\t" << cellId << "\t" << rnti << "\n";
}

// ---- Mesures PHY de l'UE : RSRP (dBm) et RSRQ (dB) de chaque cellule entendue
void
RadioLinkFailure(std::string ctx, uint64_t imsi, uint16_t cellId, uint16_t rnti)
{
    double t = Simulator::Now().GetSeconds();
    std::cout << "t=" << t << " s : RADIO LINK FAILURE  UE " << imsi << " sur la cellule "
              << cellId << std::endl;
    g_events << t << "\tRLF\t" << cellId << "\t" << rnti << "\n";
}

void
ClientTx(Ptr<const Packet> p, const Address& from, const Address& to)
{
    g_txPkts++;
}

void
UeMeasurements(uint16_t rnti, uint16_t cellId, double rsrp, double rsrq, bool serving, uint8_t cc)
{
    g_meas << Simulator::Now().GetSeconds() << "\t" << cellId << "\t" << rsrp << "\t" << rsrq
           << "\t" << serving << "\n";
}

// ---- Debit DL : on compte les octets recus par le PacketSink de l'UE
void
SinkRx(Ptr<const Packet> p, const Address& from)
{
    g_rxBytes += p->GetSize();
    g_rxPkts++;
}

void
DumpThroughput()
{
    g_thr << Simulator::Now().GetSeconds() << "\t" << g_rxBytes * 8.0 / BIN / 1e6 << "\n";
    g_rxBytes = 0;
    Simulator::Schedule(Seconds(BIN), &DumpThroughput);
}

int
main(int argc, char* argv[])
{
    double enbDist = 1000.0; // distance entre les deux eNodeB (m)
    double xStart = 100.0;   // position de depart de l'UE (m)
    double xEnd = 900.0;     // position d'arrivee de l'UE (m)
    double speed = 20.0;     // vitesse de l'UE (m/s)
    double dlRateMbps = 10.0;
    uint32_t pktSize = 1200;
    uint16_t servThr = 30;   // ServingCellThreshold (RSRQ, 0..34)
    uint16_t neighOff = 1;   // NeighbourCellOffset
    uint32_t run = 1;
    std::string hoAlgo = "a2a4"; // a2a4, a3 ou none (pas d'algorithme de handover)

    CommandLine cmd(__FILE__);
    cmd.AddValue("enbDist", "Distance entre les eNodeB (m)", enbDist);
    cmd.AddValue("xStart", "Abscisse de depart de l'UE (m)", xStart);
    cmd.AddValue("xEnd", "Abscisse d'arrivee de l'UE (m)", xEnd);
    cmd.AddValue("speed", "Vitesse de l'UE (m/s)", speed);
    cmd.AddValue("dlRate", "Debit offert descendant (Mb/s)", dlRateMbps);
    cmd.AddValue("servThr", "A2A4 ServingCellThreshold", servThr);
    cmd.AddValue("neighOff", "A2A4 NeighbourCellOffset", neighOff);
    cmd.AddValue("run", "Numero de run", run);
    cmd.AddValue("hoAlgo", "Algorithme de handover : a2a4, a3 ou none", hoAlgo);
    cmd.Parse(argc, argv);

    RngSeedManager::SetSeed(1);
    RngSeedManager::SetRun(run);
    double simTime = 1.0 + (xEnd - xStart) / speed + 1.0; // trajet + marges

    // ---- 1. LTE + EPC, meme propagation qu'en A.4 (log-distance n = 3)
    Ptr<LteHelper> lteHelper = CreateObject<LteHelper>();
    Ptr<PointToPointEpcHelper> epcHelper = CreateObject<PointToPointEpcHelper>();
    lteHelper->SetEpcHelper(epcHelper);
    lteHelper->SetAttribute("PathlossModel", StringValue("ns3::LogDistancePropagationLossModel"));
    lteHelper->SetPathlossModelAttribute("Exponent", DoubleValue(3.0));
    lteHelper->SetPathlossModelAttribute("ReferenceLoss", DoubleValue(39.0));

    // Algorithme de handover : A2 (la cellule servante devient mauvaise) puis
    // A4 (une cellule voisine est meilleure d'au moins "offset") -> handover
    if (hoAlgo == "a2a4")
    {
        lteHelper->SetHandoverAlgorithmType("ns3::A2A4RsrqHandoverAlgorithm");
        lteHelper->SetHandoverAlgorithmAttribute("ServingCellThreshold", UintegerValue(servThr));
        lteHelper->SetHandoverAlgorithmAttribute("NeighbourCellOffset", UintegerValue(neighOff));
    }
    else if (hoAlgo == "a3")
    {
        // A3 : la voisine doit depasser la servante de 3 dB pendant 256 ms
        lteHelper->SetHandoverAlgorithmType("ns3::A3RsrpHandoverAlgorithm");
        lteHelper->SetHandoverAlgorithmAttribute("Hysteresis", DoubleValue(3.0));
        lteHelper->SetHandoverAlgorithmAttribute("TimeToTrigger", TimeValue(MilliSeconds(256)));
    }
    else
    {
        // Aucun algorithme : X2 existe mais rien ne declenche le handover
        lteHelper->SetHandoverAlgorithmType("ns3::NoOpHandoverAlgorithm");
    }

    Ptr<Node> pgw = epcHelper->GetPgwNode();

    // ---- 2. RemoteHost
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
    ipv4h.Assign(internetDevices);
    Ipv4StaticRoutingHelper ipv4RoutingHelper;
    ipv4RoutingHelper.GetStaticRouting(remoteHost->GetObject<Ipv4>())
        ->AddNetworkRouteTo(Ipv4Address("7.0.0.0"), Ipv4Mask("255.0.0.0"), 1);

    // ---- 3. Deux eNodeB fixes, UE en mouvement rectiligne uniforme
    NodeContainer enbNodes;
    enbNodes.Create(2);
    NodeContainer ueNodes;
    ueNodes.Create(1);

    Ptr<ListPositionAllocator> enbPos = CreateObject<ListPositionAllocator>();
    enbPos->Add(Vector(0, 0, 0));
    enbPos->Add(Vector(enbDist, 0, 0));
    MobilityHelper mobEnb;
    mobEnb.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobEnb.SetPositionAllocator(enbPos);
    mobEnb.Install(enbNodes);

    MobilityHelper mobUe;
    mobUe.SetMobilityModel("ns3::ConstantVelocityMobilityModel");
    mobUe.Install(ueNodes);
    Ptr<ConstantVelocityMobilityModel> ueMob =
        ueNodes.Get(0)->GetObject<ConstantVelocityMobilityModel>();
    ueMob->SetPosition(Vector(xStart, 0, 0));
    ueMob->SetVelocity(Vector(0, 0, 0));
    // l'UE reste immobile pendant l'attachement, puis part a t = 1 s
    Simulator::Schedule(Seconds(1.0), &ConstantVelocityMobilityModel::SetVelocity, ueMob,
                        Vector(speed, 0, 0));

    // ---- 4. Equipements LTE, X2, IP, attachement
    NetDeviceContainer enbLteDevs = lteHelper->InstallEnbDevice(enbNodes);
    NetDeviceContainer ueLteDevs = lteHelper->InstallUeDevice(ueNodes);
    lteHelper->AddX2Interface(enbNodes); // interface X2 eNB1 <-> eNB2

    internet.Install(ueNodes);
    Ipv4InterfaceContainer ueIpIface = epcHelper->AssignUeIpv4Address(ueLteDevs);
    ipv4RoutingHelper.GetStaticRouting(ueNodes.Get(0)->GetObject<Ipv4>())
        ->SetDefaultRoute(epcHelper->GetUeDefaultGatewayAddress(), 1);
    lteHelper->Attach(ueLteDevs.Get(0), enbLteDevs.Get(0)); // attache au premier eNodeB

    // ---- 5. Trafic UDP CBR descendant
    uint16_t dlPort = 1100;
    PacketSinkHelper dlSink("ns3::UdpSocketFactory",
                            InetSocketAddress(Ipv4Address::GetAny(), dlPort));
    ApplicationContainer sinkApp = dlSink.Install(ueNodes.Get(0));
    sinkApp.Start(Seconds(0.5));
    UdpClientHelper dlClient(ueIpIface.GetAddress(0), dlPort);
    dlClient.SetAttribute("Interval", TimeValue(Seconds(pktSize * 8.0 / (dlRateMbps * 1e6))));
    dlClient.SetAttribute("PacketSize", UintegerValue(pktSize));
    dlClient.SetAttribute("MaxPackets", UintegerValue(0));
    ApplicationContainer clientApp = dlClient.Install(remoteHost);
    clientApp.Start(Seconds(1.0));
    clientApp.Get(0)->TraceConnectWithoutContext("TxWithAddresses", MakeCallback(&ClientTx));

    // ---- 6. Traces
    lteHelper->EnableTraces();
    g_meas.open("ue-meas.txt");
    g_meas << "% time\tcellId\trsrp_dBm\trsrq_dB\tserving\n";
    g_events.open("rrc-events.txt");
    g_events << "% time\tevent\tcellId\tinfo\n";
    g_thr.open("dl-throughput.txt");
    g_thr << "% time\tdl_Mbps\n";

    Config::Connect("/NodeList/*/DeviceList/*/LteUeRrc/HandoverStart",
                    MakeCallback(&HandoverStart));
    Config::Connect("/NodeList/*/DeviceList/*/LteUeRrc/HandoverEndOk",
                    MakeCallback(&HandoverEndOk));
    Config::Connect("/NodeList/*/DeviceList/*/LteUeRrc/ConnectionEstablished",
                    MakeCallback(&ConnectionEstablished));
    Config::Connect("/NodeList/*/DeviceList/*/LteUeRrc/RadioLinkFailure",
                    MakeCallback(&RadioLinkFailure));
    Config::ConnectWithoutContext(
        "/NodeList/*/DeviceList/*/ComponentCarrierMapUe/*/LteUePhy/ReportUeMeasurements",
        MakeCallback(&UeMeasurements));
    sinkApp.Get(0)->TraceConnectWithoutContext("Rx", MakeCallback(&SinkRx));
    Simulator::Schedule(Seconds(BIN), &DumpThroughput);

    Simulator::Stop(Seconds(simTime));
    Simulator::Run();
    std::cout << "RESULT hoAlgo=" << hoAlgo << " dlRate=" << dlRateMbps << " run=" << run
              << " tx=" << g_txPkts << " rx=" << g_rxPkts << " perdus=" << g_txPkts - g_rxPkts
              << std::endl;
    Simulator::Destroy();
    return 0;
}
