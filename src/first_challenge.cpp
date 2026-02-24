#include "first_challenge/first_challenge.hpp"
#include <cmath>
#include <optional>

// --- グローバル変数 ---
rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_pub_;
rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_sub_;
std::optional<nav_msgs::msg::Odometry> odometry_;
// --------------------------------------------------------------

FirstChallenge::FirstChallenge() : Node("first_challenge_node")
{
    // パブリッシャーの作成
    cmd_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

    // サブスクライバーの作成
    odom_sub_ = this->create_subscription<nav_msgs::msg::Odometry>(
        "/odom", 10,
        std::bind(&FirstChallenge::odometry_callback, this, std::placeholders::_1));
}

void FirstChallenge::odometry_callback(const nav_msgs::msg::Odometry::SharedPtr msg)
{
    // 取得したメッセージをグローバル変数に保存（※セミコロン抜けを修正しました）
    odometry_ = *msg;

    // 制御ループをここで回す
    set_cmd_vel(); 
}

bool FirstChallenge::can_move()
{
    return odometry_.has_value();
}

bool FirstChallenge::is_goal()
{
    if (calc_distance() >= 1.0) {
        return true;
    }
    return false;
}

double FirstChallenge::calc_distance()
{
    if (!can_move()) {
        return 0.0;
    }

    double x = odometry_.value().pose.pose.position.x;
    double y = odometry_.value().pose.pose.position.y;

    return std::hypot(x, y);
}

void FirstChallenge::run(float linear_x, float angular_z)
{
    geometry_msgs::msg::Twist cmd;
    cmd.linear.x = linear_x;
    cmd.angular.z = angular_z;

    cmd_pub_->publish(cmd);
}

void FirstChallenge::set_cmd_vel()
{
    // 状態1: データが来ていない
    if (!can_move()) {
        RCLCPP_INFO(this->get_logger(), "状態: Odomデータを待機中です...");
        return;
    }

    // 現在の計算上の距離を取得
    double dist = calc_distance();

    // 状態2: ゴール判定
    if (is_goal()) {
        RCLCPP_INFO(this->get_logger(), "状態: [停止] 距離 %.2f m に達したため、ゴールと判定しました", dist);
        run(0.0f, 0.0f);
    } 
    // 状態3: まだゴールしていない
    else {
        RCLCPP_INFO(this->get_logger(), "状態: [前進] 現在の距離は %.2f m です。前進します", dist);
        run(0.1f, 0.0f);
    }
}