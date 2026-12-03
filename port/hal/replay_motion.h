#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

// QA observation only. Units are world units per rt_frame tick; repeated
// positions remain samples because actor updates need not run every tick.
namespace pc_replay {
struct Position { double x=0, y=0, z=0; };
struct MotionEstimate {
    Position velocity;
    double vertical_acceleration=0;
    double vertical_residual=0;
    // A phase-stable height fit is anchored at the latest changed snapshot.
    // Its position is still the current position during an unchanged plateau.
    double vertical_age_ticks=0;
    double vertical_period_ticks=0;
    bool valid=false;
    bool quadratic=false;
};

class MotionHistory {
    struct Sample { uint64_t tick; Position position; };
    std::array<Sample,16> samples_{};
    std::array<Sample,16> epochs_{};
    std::size_t count_=0;
    std::size_t epoch_count_=0;
    uint64_t identity_=0;
    bool repeated_positions_=false;
public:
    std::size_t size() const { return count_; }
    void observe(uint64_t identity,uint64_t tick,Position position) {
        if(count_) {
            const auto &last=samples_[count_-1];
            const auto &p=last.position;
            const bool reset=identity!=identity_ || tick<last.tick ||
                tick-last.tick>32 || std::hypot(position.x-p.x,position.z-p.z)>1000 ||
                std::abs(position.y-p.y)>1000;
            if(reset) {
                count_=epoch_count_=0;
                repeated_positions_=false;
            } else if(tick==last.tick) {
                samples_[count_-1]={tick,position};
                if(epoch_count_ && epochs_[epoch_count_-1].tick==tick)
                    epochs_[epoch_count_-1]={tick,position};
                return;
            }
        }
        identity_=identity;
        const bool changed=!count_ || position.x!=samples_[count_-1].position.x ||
            position.y!=samples_[count_-1].position.y || position.z!=samples_[count_-1].position.z;
        if(changed) {
            // A long motionless pause followed by movement is a new phase,
            // not an airborne continuation across the stationary interval.
            if(repeated_positions_ && epoch_count_ && tick-epochs_[epoch_count_-1].tick>4)
                epoch_count_=0;
            if(epoch_count_==epochs_.size()) {
                std::move(epochs_.begin()+1,epochs_.end(),epochs_.begin());
                --epoch_count_;
            }
            epochs_[epoch_count_++]={tick,position};
        } else repeated_positions_=true;
        if(count_==samples_.size()) {
            std::move(samples_.begin()+1,samples_.end(),samples_.begin());
            --count_;
        }
        samples_[count_++]={tick,position};
        while(count_>1 && tick-samples_[0].tick>10) {
            std::move(samples_.begin()+1,samples_.begin()+count_,samples_.begin());
            --count_;
        }
        while(epoch_count_>1 && tick-epochs_[0].tick>10) {
            std::move(epochs_.begin()+1,epochs_.begin()+epoch_count_,epochs_.begin());
            --epoch_count_;
        }
    }
    MotionEstimate estimate() const {
        MotionEstimate out;
        if(count_<3 || samples_[count_-1].tick-samples_[0].tick<6)return out;
        const auto now=samples_[count_-1].tick;
        double mean_t=0,mean_x=0,mean_y=0,mean_z=0;
        for(std::size_t i=0;i<count_;++i) {
            mean_t-=double(now-samples_[i].tick);
            mean_x+=samples_[i].position.x;
            mean_y+=samples_[i].position.y;
            mean_z+=samples_[i].position.z;
        }
        mean_t/=count_;mean_x/=count_;mean_y/=count_;mean_z/=count_;
        double variance=0,cx=0,cy=0,cz=0;
        for(std::size_t i=0;i<count_;++i) {
            const double t=-double(now-samples_[i].tick)-mean_t;
            variance+=t*t;
            cx+=t*(samples_[i].position.x-mean_x);
            cy+=t*(samples_[i].position.y-mean_y);
            cz+=t*(samples_[i].position.z-mean_z);
        }
        if(variance<1e-8)return out;
        out.valid=true;
        out.velocity={cx/variance,cy/variance,cz/variance};

        // Keep every timestamp above for mean velocity and true stationary
        // observations. A smooth parabola cannot fit a sample-and-hold curve
        // without an odd/even bias, so fit Y only at observed change epochs
        // once a repeated snapshot establishes that actor-update cadence.
        const Sample *fit=samples_.data();
        std::size_t fit_count=count_;
        uint64_t fit_now=now;
        double fit_mean_y=mean_y;
        if(repeated_positions_) {
            if(epoch_count_ && now-epochs_[epoch_count_-1].tick>4) {
                out.velocity.y=0;
                return out;
            }
            if(epoch_count_<3)return out;
            std::array<double,15> periods{};
            std::size_t period_count=0;
            for(std::size_t i=1;i<epoch_count_;++i) {
                const auto dt=epochs_[i].tick-epochs_[i-1].tick;
                if(dt>0 && dt<=4)periods[period_count++]=double(dt);
            }
            if(!period_count)return out;
            std::sort(periods.begin(),periods.begin()+period_count);
            out.vertical_period_ticks=periods[period_count/2];
            fit_now=epochs_[epoch_count_-1].tick;
            out.vertical_age_ticks=double(now-fit_now);
            if(out.vertical_age_ticks>2*out.vertical_period_ticks) {
                out.velocity.y=0;
                out.vertical_age_ticks=out.vertical_period_ticks=0;
                return out;
            }
            fit=epochs_.data();fit_count=epoch_count_;
            fit_mean_y=0;
            for(std::size_t i=0;i<fit_count;++i)fit_mean_y+=fit[i].position.y;
            fit_mean_y/=fit_count;
        }
        if(fit_count<3 || fit_now-fit[0].tick<6)return out;

        // The derivative is evaluated at fit_now, not aged forward across an
        // unchanged snapshot. The caller can quantize its prediction using
        // vertical_age_ticks and vertical_period_ticks.
        double matrix[3][4]{};
        for(std::size_t i=0;i<fit_count;++i) {
            const double t=-double(fit_now-fit[i].tick);
            const double terms[3]={1,t,t*t};
            for(int r=0;r<3;++r) {
                for(int c=0;c<3;++c)matrix[r][c]+=terms[r]*terms[c];
                matrix[r][3]+=terms[r]*(fit[i].position.y-fit_mean_y);
            }
        }
        for(int c=0;c<3;++c) {
            int pivot=c;
            for(int r=c+1;r<3;++r)
                if(std::abs(matrix[r][c])>std::abs(matrix[pivot][c]))pivot=r;
            if(std::abs(matrix[pivot][c])<1e-8)return out;
            for(int j=c;j<4;++j)std::swap(matrix[c][j],matrix[pivot][j]);
            const double scale=matrix[c][c];
            for(int j=c;j<4;++j)matrix[c][j]/=scale;
            for(int r=0;r<3;++r)if(r!=c) {
                const double factor=matrix[r][c];
                for(int j=c;j<4;++j)matrix[r][j]-=factor*matrix[c][j];
            }
        }
        double residual=0;
        for(std::size_t i=0;i<fit_count;++i) {
            const double t=-double(fit_now-fit[i].tick);
            const double predicted=fit_mean_y+matrix[0][3]+matrix[1][3]*t+matrix[2][3]*t*t;
            residual=(std::max)(residual,std::abs(predicted-fit[i].position.y));
        }
        out.vertical_residual=residual;
        const double acceleration=2*matrix[2][3];
        // Changed airborne samples follow the matched actor's discrete
        // parabola closely. Larger residuals are a phase/landing warning.
        if(residual<=4 && std::abs(acceleration)<=2) {
            out.quadratic=true;
            out.velocity.y=matrix[1][3];
            out.vertical_acceleration=acceleration;
        }
        return out;
    }
};
} // namespace pc_replay
