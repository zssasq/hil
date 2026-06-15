from typing import TypeVar, Generic

T = TypeVar("T")


class SafeValue(Generic[T]):
    """
    对数据的封装，如果数据本身为 None,重写以下方法:
        1. 逻辑比较： == != > < >= <= bool()
        2. 算术运算： + - * /
        3. 位运算:   & | ^ ~
     如果数据不为 None, 使用原有的值
    """

    def __init__(self, value: T):
        self.value = value

    def _val(self):
        """内部安全取值"""
        return 0 if self.value is None else self.value

    def _bool(self):
        """逻辑运算时 None 当作 False"""
        return bool(self.value)

    def __bool__(self):
        return self._bool()
    
    def __int__(self):
        return int(self._val())

    def __float__(self):
        return float(self._val())

    # ---------------- 算术运算符 ----------------
    # 如果为 None，计算之后还是None
    def __add__(self, other):
        return SafeValue(None if self.value is None else self.value + self._to_val(other))

    def __radd__(self, other):
        return SafeValue(None if self.value is None else self._to_val(other) + self.value)

    def __sub__(self, other):
        return SafeValue(None if self.value is None else self.value - self._to_val(other))

    def __rsub__(self, other):
        return SafeValue(None if self.value is None else self._to_val(other) - self.value)

    def __mul__(self, other):
        return SafeValue(None if self.value is None else self.value * self._to_val(other))

    def __rmul__(self, other):
        return SafeValue(None if self.value is None else self._to_val(other) * self.value)

    def __truediv__(self, other):
        if self.value is None:
            return SafeValue(None)
        return SafeValue(self.value / self._to_val(other) if self._to_val(other) != 0 else None)

    def __rtruediv__(self, other):
        if self.value is None:
            return SafeValue(None)
        return SafeValue(self._to_val(other) / self.value if self.value != 0 else None)

    # ---------------- 比较运算符 ----------------
    def __eq__(self, other):
        if other is None:
            return self.value is None
        return self.value is not None and self.value == self._to_val(other)

    def __ne__(self, other):
        return not self.__eq__(other)

    def __lt__(self, other):
        return self.value is not None and self.value < self._to_val(other)

    def __le__(self, other):
        return self.value is not None and self.value <= self._to_val(other)

    def __gt__(self, other):
        return self.value is not None and self.value > self._to_val(other)

    def __ge__(self, other):
        return self.value is not None and self.value >= self._to_val(other)

    # ---------------- 位运算符 ----------------
    # 如果 value 为 None，所有的运算结果也为 None
    def __and__(self, other):
        return SafeValue(None if self.value is None else self.value & self._to_val(other))

    def __rand__(self, other):
        return SafeValue(None if self.value is None else self._to_val(other) & self.value)

    def __or__(self, other):
        return SafeValue(None if self.value is None else self.value | self._to_val(other))

    def __ror__(self, other):
        return SafeValue(None if self.value is None else self._to_val(other) | self.value)

    def __xor__(self, other):
        return SafeValue(None if self.value is None else self.value ^ self._to_val(other))

    def __rxor__(self, other):
        return SafeValue(None if self.value is None else self._to_val(other) ^ self.value)

    def __invert__(self):
        return SafeValue(None if self.value is None else ~self.value)

    # ---------------- 成员与身份运算符 ----------------
    def __contains__(self, item):
        if self.value is None:
            return False
        try:
            return item in self.value
        except TypeError:
            return False

    def __repr__(self):
        return f"SafeValue({repr(self.value)})"

    # ---------------- 辅助方法 ----------------
    def _to_val(self, other):
        if isinstance(other, SafeValue):
            return other._val()
        return 0 if other is None else other

    def _to_bool(self, other):
        if isinstance(other, SafeValue):
            return other._bool()
        return bool(other)
