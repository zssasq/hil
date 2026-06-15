from abc import abstractmethod, ABC


class VehDynamicInterface(ABC):
    @abstractmethod
    def get_aeb_active(self) -> bool:
        pass

    @abstractmethod
    def get_ipb_brakedeep(self) -> float:
        """
        brake pedal deep [0, 1]
        """
        pass

    @abstractmethod
    def get_fcw_active(self) -> bool:
        pass
