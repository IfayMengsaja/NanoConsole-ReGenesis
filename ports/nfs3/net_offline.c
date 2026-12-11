// SPDX-License-Identifier: GPL-2.0-or-later
// Offline-only probe backend. Never opens a socket or reports a fake connection.
#include "net.h"
#include "online.h"
static const uint8_t no_id[6]={0};
void (*online_on_packet)(const uint8_t *,const uint8_t *,int);
int online_start(Cpu *c){(void)c;return 0;}
int online_up(void){return 0;}
const uint8_t *online_id(void){return no_id;}
int online_is_peer(const uint8_t *id){(void)id;return 0;}
int online_peer_list(uint8_t (*ids)[6],int max){(void)ids;(void)max;return 0;}
void online_send(const uint8_t *dst,const uint8_t *hdr,int nh,const void *p,int n){(void)dst;(void)hdr;(void)nh;(void)p;(void)n;}
void online_pump(void){}
int pn_init(void){return 0;}
int pn_socket(int tcp){(void)tcp;return PN_ERR;}
void pn_close(int s){(void)s;}
int pn_bind(int s,uint32_t ip,uint16_t port,int reuse){(void)s;(void)ip;(void)port;(void)reuse;return PN_ERR;}
int pn_broadcast(int s){(void)s;return PN_ERR;}
int pn_nodelay(int s){(void)s;return PN_ERR;}
int pn_listen(int s,int backlog){(void)s;(void)backlog;return PN_ERR;}
int pn_accept(int s,uint32_t *ip,uint16_t *port){(void)s;(void)ip;(void)port;return PN_ERR;}
int pn_connect(int s,uint32_t ip,uint16_t port){(void)s;(void)ip;(void)port;return PN_ERR;}
int pn_connected(int s){(void)s;return PN_ERR;}
int pn_send(int s,const void *p,int n){(void)s;(void)p;(void)n;return PN_ERR;}
int pn_recv(int s,void *p,int n){(void)s;(void)p;(void)n;return PN_ERR;}
int pn_sendto(int s,const void *p,int n,uint32_t ip,uint16_t port){(void)s;(void)p;(void)n;(void)ip;(void)port;return PN_ERR;}
int pn_recvfrom(int s,void *p,int n,uint32_t *ip,uint16_t *port){(void)s;(void)p;(void)n;(void)ip;(void)port;return PN_ERR;}
int pn_readable(int s){(void)s;return 0;}
int pn_sockname(int s,uint32_t *ip,uint16_t *port){(void)s;(void)ip;(void)port;return PN_ERR;}
int pn_error(void){return PN_ENOTCONN;}
uint32_t pn_local_ip(void){return 0;}
int pn_resolve(const char *name,uint32_t *ip){(void)name;(void)ip;return 0;}
int pn_adhoc_open(uint8_t mac[6]){(void)mac;return 0;}
int pn_adhoc_send(const uint8_t mac[6],const void *p,int n){(void)mac;(void)p;(void)n;return PN_ERR;}
int pn_adhoc_recv(uint8_t mac[6],void *p,int n){(void)mac;(void)p;(void)n;return PN_ERR;}
