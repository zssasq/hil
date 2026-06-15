
import calib_convert as cc
import numpy as np




def main():

    matrix = np.array([ 
        [ 0.001637621782720089,  0.9996598958969116,    -0.026027455925941469,   -0.32499998807907107 ],
        [ -0.9999986886978149,    0.0016370669472962618,   -0.00004262318543624133,    0.0 ],
        [ 1.2405824539987775e-16, 0.026027491316199304, 0.9996612071990967, 0.7149999737739563  ],
        [ 0.0,     0.0,   0.0,  1.0  ]
    ])

    zyx = cc.rotation_matrix_to_euler_zyx(matrix)

    print('rotation_zyx',zyx)
    print('rotation_zyx_deg', np.degrees(zyx))

    xyz = cc.rotation_matrix_to_euler_xyz(matrix)
    
    print('rotation_xyz',xyz)
    print('rotation_xyz_deg', np.degrees(xyz))


def inverse(T):
    R = T[:3, :3]
    t = T[:3, 3]

    # 计算逆
    R_inv = R.T
    t_inv = -R_inv @ t

    T_inv = np.eye(4)
    T_inv[:3, :3] = R_inv
    T_inv[:3, 3] = t_inv
    return T_inv

def check_imu_accl():
    matrix = np.array([0.0925927, 0.995553, -0.0173593, 0, 
                       -0.995596, 0.092825, 0.0130885, 0, 
                       0.0146417, 0.016071, 0.999764, 0, 
                       0, 0, 0, 1]).reshape((4,4), order='F')
    
    vel_v = np.array([13.8889, 0, 0, 1]).reshape((-1, 1))
    vel_w = np.dot(matrix , vel_v)
    
    acc_v = np.array([0, 0.00773598, 0, 1]).reshape((-1, 1))
    acc_w = np.dot(matrix, acc_v)


    
    print(vel_w)
    print(acc_w)

    matrix_inv = inverse(matrix)

    acc_w[2][0] = acc_w[2][0] + 9.81 

    acc_v2 = np.dot(matrix_inv, acc_w)
    print(acc_v2)



def euler_to_direction(yaw, pitch, roll):
    # # 转为弧度
    # yaw = np.radians(yaw)
    # pitch = np.radians(pitch)
    # roll = np.radians(roll)

    # 计算方向向量（假设前向为 X 轴）
    x = np.cos(pitch) * np.cos(yaw)
    y = np.cos(pitch) * np.sin(yaw)
    z = np.sin(pitch)  # pitch 表示上下抬头

    return np.array([x, y, z])

def check_rtk_pitch():
    

    def angle_with_xy_plane_by_matrix(m):
        # 将vsc下的主从天线的点转到 wcs, 然后计算 主天线到从天线向量 和 地面的夹角
        pt_p = np.dot(m, np.array([0, 1, 0, 1]).reshape((-1, 1))).reshape(-1)
        pt_s = np.dot(m, np.array([0, -1, 0, 1]).reshape((-1, 1))).reshape(-1)

        v = pt_s - pt_p
        print(pt_p, pt_s)
        print("vec: ", v)

        ang = np.arctan(v[2]/ np.sqrt(v[0]**2 + v[1]**2))
        print("angle: ", ang)
        return ang
    
    def angle_with_xy_plane_by_euler(yaw, pitch, roll):
        mt = cc.euler_to_rotation_matrix(roll, pitch, yaw)

        pt_s = mt @ np.array([0, -1, 0])
        pt_p = mt @ np.array([0,  1, 0])

        v = pt_s - pt_p
        print(pt_p, pt_s)
        print("vec: ", v)

        # print(mt)

        ang = np.arctan(v[2]/ np.sqrt(v[0]**2 + v[1]**2))

        print('angle: ', ang)
        return ang
    

    # 实车数据
    roll = 0.01880350   
    pitch = 0.02063668
    yaw = 6.12773285

    # z 旋转 pi/2, 0, 0
    # 车辆的姿态描述为 NED 坐标系
    # 根据 RTK 的外参，计算RTK在ego坐标系的旋转角
    # 

    mt_v = cc.euler_to_rotation_matrix(roll, pitch, yaw)
    mt_t = cc.euler_to_rotation_matrix(0, 0, 1.522654497)

    mt_rtk = mt_t @ mt_v
    print('zyx', cc.rotation_matrix_to_euler_zyx(mt_rtk))
    

    # return

    # vec:  [-0.31036612 -1.97541372 -0.03759678]
    # 
    # pitch: -0.23059434, yaw = 1.36720204

    gnss2v = np.array([
                [ 0.001637621782720089, 0.9996598958969116,  -0.026027455925941469, ],
                [ -0.9999986886978149, 0.0016370669472962618, -0.00004262318543624133 ],
                [ 1.2405824539987775e-16, 0.026027491316199304, 0.9996612071990967 ]
            ])
     
    print('gnss zyx', cc.rotation_matrix_to_euler_zyx(gnss2v))
    rtk2gnss = cc.euler_to_rotation_matrix(0, 0, np.pi)

    rtk2v = rtk2gnss @ gnss2v
    print('rtk zyx', cc.rotation_matrix_to_euler_zyx(rtk2v))
    
    mt_rtk = rtk2v @ mt_v
    print('zyx', cc.rotation_matrix_to_euler_zyx(mt_rtk))
   





def check_vehicle_matrix():
    mat = np.array([-0.228616, 0.973493, -0.00673984, 0, 
                    -0.972495, -0.228054, 0.0473826, 0, 
                    0.0445896, 0.0173869, 0.998854, 0, 
                    49.823, -599.201, 12.0211, 1]).reshape((4, 4), order='F')
    
    # p = np.array([[]])
    angle1 = cc.rotation_matrix_to_euler_xyz(mat)
    angle2 = cc.rotation_matrix_to_euler_zyx(mat)

    print('xyz', angle1)
    print('zyx', angle2)

    # xyz (-0.01740509048544904, 0.04460438898370942, 1.801685926513182)
    # zyx (0.04740142880427058, 0.0067398910277463, 1.8014575353269706)

    # rt:[0.0474014, 0.00673989, 1.80146]
    # orit_ypr:(0.00673989,0.0474014, 1.80146)

    # pitch, roll, yaw
    # yaw, pitch, roll


if __name__ == '__main__':
    # main()

    # body2world()

    # check_vehicle_matrix()

    check_rtk_pitch()