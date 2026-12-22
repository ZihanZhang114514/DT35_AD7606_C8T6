/*结构体，存储红外传感器电压映射函数*/
struct Senser {
    float quadratic_coefficient;  // 距离拟合函数二次项系数
    float linear_coefficient ; // 距离拟合函数线性项系数（一次项）
    float constant_term; // 距离拟合函数常数项系数（零次项）
};

struct Senser sensor1 = {4.37852495e-5, 0.956544768, 62.8477975}; // 红外传感器1的拟合函数系数
struct Senser sensor2 = {0, 0.99837116, 50.90022347}; // 红外传感器2的拟合函数系数
