# This file illustrates usage of the FlowGenerator

import struct
import socket,time
import sys, random
sys.path.append(".")
import flame

class Generator(FlowGenerator):

    # BEGIN User parameters
    addrDotted = "209.85.135.106" # source IP address
    dstAddrDotted = "82.130.102.116" # (first) destination IP address
    startHuRead = "2007-08-20 00:16:00" # start time
    endHuRead = "2007-08-20 00:26:00" # end time
    MAX_FLOWS = 100000 # maximum number of flows
    # END

    addr = flame.ip2int(addrDotted)
    dstAddr = flame.ip2int(dstAddrDotted)
    start = int(time.mktime(time.strptime(startHuRead,'%Y-%m-%d %H:%M:%S'))) * 1000
    end = int(time.mktime(time.strptime(endHuRead,'%Y-%m-%d %H:%M:%S'))) * 1000

    sourceIPaddress = addr
    destIPaddress = dstAddr
    protocol = flame.UDP;
    sourcePort = int(random.uniform(10000,65655))
    destPort = 137
    packets = 1
    octets = 78
    flowDurMsec = 0
    flags = 0

    interArrivalMsec = 0
    flowCount = 0
    destIPaddressPeriod = int(random.uniform(100,200))
    iarmsecPeriod = 5
    time = start

    def pygetFlow(self):
        self.flowCount += 1
        if self.flowCount % self.destIPaddressPeriod == 0:
            self.destIPaddressPeriod = int(random.uniform(100,200))
            self.destIPaddress += random.uniform(-70,-60)
        else:
            self.destIPaddress += flame.ran([1,2,-1],[0.96,0.02,0.02])
        if self.flowCount % self.iarmsecPeriod == 0:
            self.interArrivalMsec = int(random.uniform(60,70))
        else:
            self.interArrivalMsec = int(random.uniform(0,5))
        self.time = self.time + self.interArrivalMsec
        flow = flame.Flow(self.sourceIPaddress, self.destIPaddress, self.sourcePort, self.destPort,
                          self.packets, self.octets, self.time,
                          self.time + self.flowDurMsec, self.flags, self.protocol)
        flow.displayFlowHR()
        self.getFlow(int(self.sourceIPaddress),
                     int(self.destIPaddress),
                     int(self.sourcePort),
                     int(self.destPort),
                     int(self.packets),
                     int(self.octets),
                     int(self.time),
                     int(self.time + self.flowDurMsec),
                     self.flags,
                     self.protocol)
        if self.flowCount == self.MAX_FLOWS:
            self.stop()
        return
