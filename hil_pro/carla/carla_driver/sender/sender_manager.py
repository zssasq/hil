from typing import List
from .base_sender import BaseSender


class SenderManager:
    def __init__(self) -> None:
        self.senders: List[BaseSender] = []

    def AddSender(self, sender: BaseSender) -> None:
        self.senders.append(sender)

    def Start(self):
        for sender in self.senders:
            sender.Start()

    def Stop(self):
        for sender in self.senders:
            sender.Stop()

    def Join(self):
        for sender in self.senders:
            sender.Join()

    def __del__(self):
        self.senders.clear()
