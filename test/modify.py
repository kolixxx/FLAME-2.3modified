# This file illustrates usage of the FlowModifier
# for modifying and deleting flows.

import sys
sys.path.append(".")
import flame

class Modifier(FlowModifier):

    # Get parameters
    startHR = "2007-08-18 7:30:52"
    endHR = "2007-08-18 7:36:02"

    dstPortNew = 2222

    # Parameter conversion:
    start = flame.time2ms(startHR)
    end = flame.time2ms(endHR)

    def modifyFlow(self, flow):
        output = 1
        self.modify(output, flow.addr, flow.dstAddr, flow.port, flow.dstPort,
                    flow.dPkts, flow.dOctets, flow.start, flow.end, flow.flags, flow.prot)

    def deleteFlow(self, flow):
        output = 0
        self.modify(output, flow.addr, flow.dstAddr, flow.port, flow.dstPort,
                    flow.dPkts, flow.dOctets, flow.start, flow.end, flow.flags, flow.prot)

    # Modify conditions and actions below to meet your needs
    def pymodify(self):
        flow = flame.Flow(self.get_addr(), self.get_dstAddr(), self.get_port(), self.get_dstPort(),
                          self.get_dPkts(), self.get_dOctets(),
                          self.get_start(), self.get_end(), self.get_tcpFlags(), self.get_prot())
        # Modify flows
        if self.get_addr1() == 129:
            flow.dstPort = self.dstPortNew
            self.modifyFlow(flow)
        # Delete flows
        elif self.get_prot() == 6:
            self.deleteFlow(flow)
        else:
            self.modifyFlow(flow)
        return
