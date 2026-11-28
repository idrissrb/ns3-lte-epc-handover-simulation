/*
 * TP3 - Partie A - Questions 3, 4 et 5
 * 1 eNodeB + 1 UE + RemoteHost, flux UDP descendant (DL) et montant (UL) simultanes.
 *
 *   A.3 : debit DL/UL en fonction du temps  -> DlRlcStats.txt / UlRlcStats.txt
 *   A.4 : debit et RSRP en fonction de la distance (UE fixe)  -> --distance=...
 *   A.5 : UE en RandomWalk2d a differentes vitesses           -> --mobility=walk --speed=...
 *
 * Exemples :
 *   ./ns3 run "tp3-a-lte --distance=100"
 *   ./ns3 run "tp3-a-lte --mobility=walk --speed=20 --run=3"
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/internet-module.h"
#include "ns3/lte-module.h"
#include "ns3/mobility-module.h"
#include "ns3/point-to-point-module.h"

#include <fstream>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("Tp3ALte");

// Enregistre la position de l'UE et sa distance a l'eNodeB toutes les 0,1 s (A.5)
static void
LogPosition(Ptr<Node> ue, Ptr<Node> enb, std::ofstream* f)
{
    Ptr<MobilityModel> m = ue->GetObject<MobilityModel>();
    Vector p = m->GetPosition();
    *f << Simulator::Now().GetSeconds() << "\t" << p.x << "\t" << p.y << "\t"
       << m->GetDistanceFrom(enb->GetObject<MobilityModel>()) << "\n";
    Simulator::Schedule(Seconds(0.1), &LogPosition, ue, enb, f);
}

int
main(int argc, char* argv[])
{
    double distance = 100.0;      // distance UE - eNodeB (m) en mode fixe
    std::string mobility = "fixed"; // "fixed" ou "walk"
    double speed = 5.0;           // vitesse (m/s) en mode walk
    double area = 1000.0;         // demi-cote de la zone du RandomWalk (m)
    double simTime = 10.0;        // duree (s)
    double dlRateMbps = 30.0;     // debit offert DL (Mb/s) : > capacite -> saturation
    double ulRateMbps = 30.0;     // debit offert UL (Mb/s)
    uint32_t pktSize = 1200;      // taille des paquets UDP (octets)
    double epoch = 0.1;           // periode d'echantillonnage des traces RLC/PDCP (s)
    uint32_t run = 1;             // numero de run (graine aleatoire)
    std::string pathloss = "logdist"; // "logdist" (realiste) ou "friis" (espace libre)
    double plExp = 3.0;           // exposant d'affaiblissement (log-distance)
    std::string fading = "";      // "", "EPA_3kmph" (pieton) ou "EVA_60kmph" (vehicule)

    CommandLine cmd(__FILE__);
    cmd.AddValue("distance", "Distance UE - eNodeB (m), mode fixed", distance);
    cmd.AddValue("mobility", "Mobilite de l'UE : fixed ou walk", mobility);
    cmd.AddValue("speed", "Vitesse de l'UE en mode walk (m/s)", speed);
    cmd.AddValue("area", "Demi-cote de la zone du RandomWalk (m)", area);
    cmd.AddValue("simTime", "Duree de la simulation (s)", simTime);
    cmd.AddValue("dlRate", "Debit offert descendant (Mb/s)", dlRateMbps);
    cmd.AddValue("ulRate", "Debit offert montant (Mb/s)", ulRateMbps);
    cmd.AddValue("pktSize", "Taille des paquets UDP (octets)", pktSize);
    cmd.AddValue("epoch", "Periode des traces RLC/PDCP (s)", epoch);
    cmd.AddValue("run", "Numero de run (RngSeedManager::SetRun)", run);
    cmd.AddValue("pathloss", "Modele de propagation : logdist ou friis", pathloss);
    cmd.AddValue("plExp", "Exposant du modele log-distance", plExp);
    cmd.AddValue("fading", "Trace d'evanouissements : EPA_3kmph ou EVA_60kmph", fading);
    cmd.Parse(argc, argv);

    RngSeedManager::SetSeed(1);
    RngSeedManager::SetRun(run);

    // Periode d'echantillonnage des fichiers DlRlcStats/UlRlcStats (defaut 0,25 s)
    Config::SetDefault("ns3::RadioBearerStatsCalculator::EpochDuration",
                       TimeValue(Seconds(epoch)));

    // ---- 1. Helpers LTE + EPC
    Ptr<LteHelper> lteHelper = CreateObject<LteHelper>();
    Ptr<PointToPointEpcHelper> epcHelper = CreateObject<PointToPointEpcHelper>();
    lteHelper->SetEpcHelper(epcHelper);

    // Modele de propagation. Par defaut ns-3 utilise Friis (espace libre) : la cellule
    // porterait a plusieurs dizaines de km. Log-distance : L(d) = L0 + 10*n*log10(d/1m),
    // avec L0 = 39 dB (perte de Friis a 1 m pour ~2,1 GHz) et n = 3 (milieu urbain).
    if (pathloss == "logdist")
    {
        lteHelper->SetAttribute("PathlossModel",
                                StringValue("ns3::LogDistancePropagationLossModel"));
        lteHelper->SetPathlossModelAttribute("Exponent", DoubleValue(plExp));
        lteHelper->SetPathlossModelAttribute("ReferenceLoss", DoubleValue(39.0));
    }
    // Evanouissements rapides (fading) : traces fournies avec le module LTE.
    // Elles reproduisent le canal d'un pieton (EPA, 3 km/h) ou d'un vehicule (EVA, 60 km/h).
    if (!fading.empty())
    {
        lteHelper->SetAttribute("FadingModel", StringValue("ns3::TraceFadingLossModel"));
        lteHelper->SetFadingModelAttribute(
            "TraceFilename",
            StringValue(std::string(PROJECT_SOURCE_PATH) +
                        "/src/lte/model/fading-traces/fading_trace_" + fading + ".fad"));
        lteHelper->SetFadingModelAttribute("TraceLength", TimeValue(Seconds(10)));
        lteHelper->SetFadingModelAttribute("SamplesNum", UintegerValue(10000));
        lteHelper->SetFadingModelAttribute("WindowSize", TimeValue(Seconds(0.5)));
        lteHelper->SetFadingModelAttribute("RbNum", UintegerValue(100));
    }
    Ptr<Node> pgw = epcHelper->GetPgwNode();

    // ---- 2. RemoteHost relie au PGW (SGi)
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
    Ipv4Address remoteHostAddr = internetIpIfaces.GetAddress(1);

    Ipv4StaticRoutingHelper ipv4RoutingHelper;
    ipv4RoutingHelper.GetStaticRouting(remoteHost->GetObject<Ipv4>())
        ->AddNetworkRouteTo(Ipv4Address("7.0.0.0"), Ipv4Mask("255.0.0.0"), 1);

    // ---- 3. eNodeB (fixe en (0,0)) et UE
    NodeContainer enbNodes;
    enbNodes.Create(1);
    NodeContainer ueNodes;
    ueNodes.Create(1);

    MobilityHelper mobEnb;
    mobEnb.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    mobEnb.Install(enbNodes); // position par defaut (0,0,0)

    MobilityHelper mobUe;
    if (mobility == "walk")
    {
        // Depart a cote de l'eNodeB, puis marche aleatoire a vitesse constante
        mobUe.SetPositionAllocator("ns3::RandomRectanglePositionAllocator",
                                   "X", StringValue("ns3::UniformRandomVariable[Min=-50|Max=50]"),
                                   "Y", StringValue("ns3::UniformRandomVariable[Min=-50|Max=50]"));
        std::ostringstream v;
        v << "ns3::ConstantRandomVariable[Constant=" << speed << "]";
        mobUe.SetMobilityModel("ns3::RandomWalk2dMobilityModel",
                               "Bounds", RectangleValue(Rectangle(-area, area, -area, area)),
                               "Speed", StringValue(v.str()),
                               "Mode", StringValue("Time"),
                               "Time", TimeValue(Seconds(2.0)));
    }
    else
    {
        Ptr<ListPositionAllocator> pos = CreateObject<ListPositionAllocator>();
        pos->Add(Vector(distance, 0, 0));
        mobUe.SetPositionAllocator(pos);
        mobUe.SetMobilityModel("ns3::ConstantPositionMobilityModel");
    }
    mobUe.Install(ueNodes);

    // ---- 4. Equipements LTE, IP, attachement
    NetDeviceContainer enbLteDevs = lteHelper->InstallEnbDevice(enbNodes);
    NetDeviceContainer ueLteDevs = lteHelper->InstallUeDevice(ueNodes);
    internet.Install(ueNodes);
    Ipv4InterfaceContainer ueIpIface = epcHelper->AssignUeIpv4Address(ueLteDevs);
    ipv4RoutingHelper.GetStaticRouting(ueNodes.Get(0)->GetObject<Ipv4>())
        ->SetDefaultRoute(epcHelper->GetUeDefaultGatewayAddress(), 1);
    lteHelper->Attach(ueLteDevs.Get(0), enbLteDevs.Get(0));

    // ---- 5. Trafic UDP CBR : DL (RemoteHost -> UE) et UL (UE -> RemoteHost)
    uint16_t dlPort = 1100;
    uint16_t ulPort = 2000;
    Time dlInterval = Seconds(pktSize * 8.0 / (dlRateMbps * 1e6));
    Time ulInterval = Seconds(pktSize * 8.0 / (ulRateMbps * 1e6));

    PacketSinkHelper dlSink("ns3::UdpSocketFactory",
                            InetSocketAddress(Ipv4Address::GetAny(), dlPort));
    PacketSinkHelper ulSink("ns3::UdpSocketFactory",
                            InetSocketAddress(Ipv4Address::GetAny(), ulPort));
    ApplicationContainer sinks;
    sinks.Add(dlSink.Install(ueNodes.Get(0)));
    sinks.Add(ulSink.Install(remoteHost));

    UdpClientHelper dlClient(ueIpIface.GetAddress(0), dlPort);
    dlClient.SetAttribute("Interval", TimeValue(dlInterval));
    dlClient.SetAttribute("PacketSize", UintegerValue(pktSize));
    dlClient.SetAttribute("MaxPackets", UintegerValue(0)); // 0 = illimite
    UdpClientHelper ulClient(remoteHostAddr, ulPort);
    ulClient.SetAttribute("Interval", TimeValue(ulInterval));
    ulClient.SetAttribute("PacketSize", UintegerValue(pktSize));
    ulClient.SetAttribute("MaxPackets", UintegerValue(0));
    ApplicationContainer clients;
    clients.Add(dlClient.Install(remoteHost));
    clients.Add(ulClient.Install(ueNodes.Get(0)));

    const double tStart = 1.0; // apres l'attachement
    sinks.Start(Seconds(0.5));
    clients.Start(Seconds(tStart));

    // ---- 6. Traces LTE : RLC/PDCP (debit) + PHY (RSRP/SINR dans DlRsrpSinrStats.txt)
    lteHelper->EnableTraces();

    std::ofstream posFile("position.txt"); // temps x y distance
    posFile << "% time\tx\ty\tdistance\n";
    Simulator::Schedule(Seconds(0), &LogPosition, ueNodes.Get(0), enbNodes.Get(0), &posFile);

    Simulator::Stop(Seconds(simTime));
    Simulator::Run();

    // Resume : debit moyen applicatif sur [tStart, simTime]
    double dur = simTime - tStart;
    double dlMbps = DynamicCast<PacketSink>(sinks.Get(0))->GetTotalRx() * 8.0 / dur / 1e6;
    double ulMbps = DynamicCast<PacketSink>(sinks.Get(1))->GetTotalRx() * 8.0 / dur / 1e6;
    std::cout << "RESULT mobility=" << mobility << " distance=" << distance << " speed=" << speed
              << " run=" << run << " fading=" << (fading.empty() ? "aucun" : fading) << " dlMbps=" << dlMbps << " ulMbps=" << ulMbps << std::endl;

    Simulator::Destroy();
    return 0;
}
