/* What carries the link's packets (naval_link.c) for the direct and the local way: an unreliable post office. Packets
 * of at most NAVAL_PACKET_MOST bytes may be lost, doubled or come in another order; naval_link.c puts that right. Its
 * own carrier is UDP. Only naval_link.c and a carrier's own file include this.
 *
 * A later naval_link_uds.c, the 3DS's local wireless, gives `naval_carrier_uds`; naval_link.c built with NAVAL_LINK_UDS
 * defined uses it for the local way instead of UDP's broadcast. What it has to do:
 *   - host (announce is called, listen_near is not): udsInit and udsCreateNetwork for two nodes; the packet given to
 *     announce goes into the network's beacon as application data (udsSetApplicationData, at most 200 bytes: an
 *     announcement has 56), so it only has to be set again when it changes.
 *   - guest, searching (listen_near(1)): udsScanBeacons on a thread of its own, since it blocks while it scans; each
 *     network's application data comes out of receive as a packet from a place that stands for that network (`ip` an
 *     index of its own, `port` 0).
 *   - guest, joining: the first send to such a place starts udsConnectNetwork (it blocks too: the same thread) and
 *     answers 0 until the network is joined; the link says hello again several times a second, so nothing is kept.
 *   - after that send is udsSendTo to the other node (the host is node 1, UDS_HOST_NETWORKNODEID) and receive is
 *     udsPullPacket, which does not block; both work with packets up to UDS_DATAFRAME_MAXSIZE, 1478 bytes.
 *   - close: udsDisconnectNetwork or udsDestroyNetwork, then udsExit.
 *   - to be found out on the console: what becomes of the Wi-Fi connection and of soc:u's sockets (the debugging
 *     server's) while the local wireless is up. */
#ifndef NAVAL_CARRIER_H
#define NAVAL_CARRIER_H

#include <stdint.h>

#define NAVAL_PACKET_MOST 1100 /* bytes */

typedef struct NavalPlace { /* where a packet goes or comes from */
    uint32_t ip;            /* host order: 192.168.0.1 is 0xC0A80001 */
    uint16_t port;
} NavalPlace;

typedef struct NavalCarrier {
    int (*open)(void);                                                    /* 0 when there is no network */
    int (*listen_near)(int on);                                           /* hear the announcements too, or no more */
    int (*send)(const NavalPlace *to, const void *packet, unsigned size); /* 0 when it could not go out */
    int (*announce)(const void *packet, unsigned size);                   /* to everybody near who listens */
    unsigned (*receive)(NavalPlace *from, void *packet, unsigned room);   /* the next packet's size; 0 for none */
    void (*close)(void);
} NavalCarrier;

#ifdef NAVAL_LINK_UDS
extern const NavalCarrier naval_carrier_uds;
#endif

#endif
