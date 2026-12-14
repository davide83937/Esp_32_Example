#ifndef PID_H
#define PID_H

struct data_pid{
    float e_p;
    float e_i;
    float e_t;
};

class PID {
public:
    float Kp;
    float Ki;
    float Kd;
    float target;
    
    float error;
    float previousError;
    
    float pid_p_result;
    float pid_i_result;
    float pid_d_result;

    // Costruttore
    PID(float kp, float ki, float kd, float target_val) {
        Kp = kp;
        Ki = ki;
        Kd = kd;
        target = target_val;
        
        error = 0.0f;
        previousError = 0.0f;
        pid_p_result = 0.0f;
        pid_i_result = 0.0f;
        pid_d_result = 0.0f;
    }

    void reset_derivative() {
        error = 0.0f;
        previousError = 0.0f;
    }

    void reset_integral() {
        pid_i_result = 0.0f;
    }

    void reset() {
        reset_integral();
        reset_derivative();
    }

    void evaluate_error(float current_target, float actual_value) {
        previousError = error;
        error = current_target - actual_value;
    }

    void evaluate_error_kp() {
        pid_p_result = Kp * error;
    }

    void saturation_p(float min_val, float max_val) {
        if (pid_p_result > max_val) {
            pid_p_result = max_val;
        } else if (pid_p_result < min_val) {
            pid_p_result = min_val;
        }
    }

    void evaluate_error_ki(float dt) {
        pid_i_result += Ki * error * dt;
    }

    void saturation_i(float min_val, float max_val) {
        if (pid_i_result > max_val) {
            pid_i_result = max_val;
        } else if (pid_i_result < min_val) {
            pid_i_result = min_val;
        }
    }

    void evaluate_error_kd(float dt) {
        // Evitiamo divisioni per zero se dt dovesse essere 0
        if (dt > 0.0f) {
            pid_d_result = Kd * (error - previousError) / dt;
        } else {
            pid_d_result = 0.0f;
        }
    }

    void saturation_d(float min_val, float max_val) {
        if (pid_d_result > max_val) {
            pid_d_result = max_val;
        } else if (pid_d_result < min_val) {
            pid_d_result = min_val;
        }
    }

    data_pid get_data_pid(){
        data_pid dp;
        dp.e_p = pid_p_result;
        dp.e_i = pid_i_result;
        dp.e_t = pid_p_result + pid_i_result + pid_d_result;
        return dp;
    }

    float evaluate_total_error() {
        return pid_p_result + pid_i_result + pid_d_result;
    }
};

#endif